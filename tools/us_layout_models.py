"""Link a matched US code object and the actual generated models it uses.

Replay recompiles both parts, checks every output digest, and never opens
the original US image. Discovery only infers model addresses from the
reference; the emitted bytes always come from the linked objects.
"""
import argparse
from collections import defaultdict, deque
from hashlib import sha256
import json
import os
from pathlib import Path
import re
import subprocess

import link
import us_match as matcher
from shc_object import SECTIONS, definitions, records, references, section_table
from us_layout_start import assemble, compile_c
from us_verify import binaries, checked_original

def place_groups(entries):
    out=defaultdict(list)
    for addr,sec in entries:
        out[addr].append(sec)
    return sorted(out.items())

def place_split(objects, groups, target):
    lines, chunk, length = [], [], 0
    for address, sections in groups:
        size = len("".join(sections)) + len(sections) + 12
        if chunk and length + size > 400:
            lines.append(chunk)
            chunk, length = [], 0
        chunk.append((address, sections))
        length += size
    lines = ["start " + ",".join(f'{",".join(sec)}({addr:08x})' for addr, sec in row)
             for row in lines]
    return link.place(objects, chunk, target, *lines)


def compile_data(root, source, fonts):
    """Build initialized-only C data, with the font arrays in separate sections."""
    source = Path(source)
    text = source.read_bytes()
    if fonts:
        source_text = text.decode()
        declarations = dict(re.findall(
            r"(?ms)^static (const (?:Uint32|Sint8) (font_(?:wide|ascii|widths))\[[^\n].*?^\};)",
            source_text))
        names = ("wide", "ascii", "widths")
        if set(declarations.values()) != {"font_" + n for n in names}:
            raise ValueError("bitmap font declaration inventory changed")
        by_name = {name: declaration for declaration, name in declarations.items()}
        macros = re.findall(r"(?m)^#define (?:GLYPH_SIZE|GLYPH_WORDS|WIDE_GLYPHS|ASCII_GLYPHS)\b.*$", source_text)
        if len(macros) != 4:
            raise ValueError("bitmap font dimensions changed")
        text = ("#include <ninja.h>\n" + "\n".join(macros) + "\n"
                + "\n".join(f"#pragma section {n}\n{by_name['font_' + n]}" for n in names) + "\n").encode()
    copy = root / source.name
    copy.write_bytes(text)
    obj = compile_c(copy, Path("tools/shc-v5.1r03"), asm=False,
                    includes="sdk/include,src,build/gen/src,build/gen/sdk")
    if any(code or name.startswith("B") for name, (_, _, code) in section_table(obj).items()):
        raise ValueError(f"{source}: data-only recipe emitted code or BSS")
    return obj


def native_vertex_parameter_headers(text, sections):
    """Rebuild the US parameter headers and relocate the shared literal pool."""
    def function(name):
        match = re.search(r"(?m)^" + name + r":[^\n]*\n", text)
        if not match:
            raise ValueError(f"missing compiler entry {name}")
        end = re.search(r"(?m)^_\w+:[^\n]*; function:", text[match.end():])
        body = text[match.end():match.end() + end.start()]
        lines = [line for line in body.splitlines()
                 if line.strip() and not line.lstrip().startswith(";")]
        rts = next(i for i, line in enumerate(lines) if line.strip() == "RTS")
        return lines[:rts + 2]

    trans = function("_njStartVertexNonTexTrans")
    opaque = function("_njStartVertexTexOpaque")
    # This native translucent form writes the same TSP word into both
    # slots with one intervening unwritten word instead of just once.
    twice = trans.copy()
    head = next(i for i, line in enumerate(twice) if line.split() == ["ADD", "#12,R4"])
    load = next(i for i, line in enumerate(twice) if line.split() == ["MOV.L", "@(8,R6),R3"])
    if twice[load + 1].split() != ["MOV.L", "R3,@-R4"]:
        raise ValueError("translucent header writes changed")
    twice[head] = "          ADD         #20,R4"
    twice[load + 2:load + 2] = [twice[load], "          ADD         #-4,R4", twice[load + 1]]
    # The non-textured opaque form expands the same blend operation as the
    # textured opaque header, but duplicates TSP in the texture slot and
    # leaves one word unwritten. Preserve the native register lifetimes.
    if len(opaque) != 40 or opaque[23].split() != ["MOV.L", "@(8,R6),R0"]:
        raise ValueError("opaque header schedule changed")
    first = [opaque[i] for i in (0, 1, 2, 3, 4, 5, 7, 10, 13, 6, 12, 8,
                                  9, 15, 11, 19, 20, 14, 24, 16)]
    first.extend((opaque[23].replace(",R0", ",R5"), "          ADD         #20,R4",
                  opaque[17], opaque[25].replace(",R0", ",R5"),
                  opaque[26].replace(",R0", ",R5"), opaque[27].replace("R0,", "R5,"),
                  "          ADD         #-4,R4", opaque[27].replace("R0,", "R5,")))
    first.extend(opaque[28:])
    body = [(None, first), ("_njStartVertexNonTexTrans", trans), (None, twice),
            ("_njStartVertexTexOpaque", opaque)]
    # Add the native two-texture variants that consume the staged words.
    cached_opaque = function("_njStartVertexTexOpaqueCachedUS")
    cached_trans = function("_njStartVertexTexTransCachedUS")
    if len(cached_opaque) != 48 or len(cached_trans) != 42:
        raise ValueError("unexpected cached header compiler extent")
    mask, factor = cached_opaque[26], cached_opaque[12]
    if "03EFFFFF" not in mask or "20080000" not in factor:
        raise ValueError("cached header blend schedule changed")
    swap = lambda line: re.sub(r"\bR([56])\b", lambda m: "R6" if m[1] == "5" else "R5",
                               line)
    cached_opaque[12], cached_opaque[26] = swap(mask), swap(factor)
    cached_opaque[27:36] = [swap(line) for line in cached_opaque[27:36]]
    body.extend((("_njStartVertexTexOpaqueCachedUS", cached_opaque),
                 ("_njStartVertexTexTrans", function("_njStartVertexTexTrans")),
                 ("_njStartVertexTexTransCachedUS", cached_trans),
                 ("_njStartVertexTexPunch", function("_njStartVertexTexPunch"))))
    read = re.compile(r"^\s*MOV\.L\s+(L\d+)\+(\d+),R(\d+)\s*;\s*(\S+)")
    literals = ["__nj_parameterkm_", "H'FC000000", "__nj_sq_base_",
                "H'FF000038", "H'FF00003C", "H'03FFFFFF", "H'E0000000",
                "H'03EFFFFF", "H'20080000", "__nj_listtype_",
                "_nj_us_cached_texture", "_nj_us_cached_tsp",
                "H'94000000", "H'F8FFFFFF", "H'04000000"]
    address = sections["P"][0]
    pool_base = sections["LIT"][0]
    compiler_pools = {}
    for _, lines in body:
        for line in lines:
            if (m := read.match(line)) and m[1] not in compiler_pools:
                declarations = re.search(r"(?m)^" + m[1] + r":[^\n]*\n"
                    r"((?:[ \t]*\.(?:RES|DATA)\.[WL][^\n]*\n)+)", text)
                if not declarations:
                    raise ValueError("compiler header pool changed")
                words, offset = {}, 0
                for directive, kind, value in re.findall(
                    r"\.(RES|DATA)\.([WL])[ \t]+([^\r\n]+)", declarations[1]):
                    value = value.strip()
                    if directive == "DATA":
                        words[offset] = value
                    size = 4 if kind == "L" else 2
                    offset += size if directive == "DATA" else size * int(value)
                compiler_pools[m[1]] = words
    for name, lines in body:
        p = address
        for i, line in enumerate(lines):
            active = line.partition(";")[0]
            if match := read.match(line):
                label, offset, register, value = match.groups()
                offset = int(offset)
                if value not in literals or compiler_pools[label].get(offset) != value:
                    raise ValueError(f"unexpected vertex header literal: {value}, {label}+{offset}")
                slot = literals.index(value) * 4
                distance = pool_base + slot - (((p + 2 * i) & ~3) + 4)
                if not 0 <= distance <= 1020 or distance % 4:
                    raise ValueError("native vertex header pool is out of range")
                lines[i] = f"          MOV.L       @({distance},PC),R{register}"
            elif re.search(r"\bL\d+\b", active):
                raise ValueError("unsupported vertex header branch or literal")
        address += 2 * len(lines)
    if address - sections["P"][0] != sections["P"][1]:
        raise ValueError("native vertex header size changed")
    return ("".join(f"          .EXPORT     {name}\n" for name, _ in body if name)
            + "".join(f"          .IMPORT     {value}\n" for value in literals if value.startswith("_"))
            + "          .SECTION    P,CODE,ALIGN=4\n"
            + "".join((name + ":\n" if name else "") + "\n".join(lines) + "\n"
                      for name, lines in body)
            + ("          .SECTION    LIT,DATA,ALIGN=4\n"
               + "".join(f"          .DATA.L     {value}\n" for value in literals))
            + "          .END\n")


def native_vertex_texture_number(text, sections):
    """Place the compiler's ordinary texture setter and its shared constants."""
    lo = text.index("\n_njSetkmTextureNum:") + 1
    hi = text.index("\n_njSetkmTextureNumCachedUS:", lo) if "\n_njSetkmTextureNumCachedUS:" in text else text.index("\n_njSetkmTextureNumG:", lo)
    block = text[lo:hi]
    reads = {
        "__nj_parameterkm_": ("TP", 0), "__nj_current_texlist": ("TLIT", 0),
        "__nj_current_texture": ("TLIT", 4), "__nj_current_texture_bank": ("TLIT", 8),
        "H'001FFFFF": ("TLIT", 12), "H'00100000": ("TLIT", 16),
    }
    load = re.compile(r"^\s*MOV\.L\s+(L\d+)\+(\d+),R(\d+)\s*;\s*(\S+)\s*$")
    match = next(m for line in block.splitlines() if (m := load.match(line)))
    label = match[1]
    block = block.split("\n" + label + ":", 1)[0]
    pool = re.search(r"(?m)^" + label + r":[^\n]*\n"
                     r"((?:[ \t]*\.(?:RES|DATA)\.[WL][^\n]*\n)+)", text)
    if not pool:
        raise ValueError("texture setter compiler literal pool changed")
    base = sections["P"][0]
    lines, found, size = [], set(), 0
    for line in block.splitlines():
        active = line.partition(";")[0].rstrip()
        if not active:
            continue
        if active.endswith(":"):
            lines.append(active)
            continue
        if m := load.match(line):
            name = m[4]
            if m[1] != label or name not in reads:
                raise ValueError("texture setter literal changed")
            section, slot = reads[name]
            target = sections[section][0] + slot
            distance = target - (((base + size) & ~3) + 4)
            if not 0 <= distance <= 1020 or distance % 4:
                raise ValueError("texture setter pool is out of range")
            active = f"          MOV.L       @({distance},PC),R{m[3]}"
            found.add(name)
        lines.append(active)
        size += 2
    if found != reads.keys() or size != sections["P"][1]:
        raise ValueError("texture setter code/pool inventory changed")
    for name in reads:
        if not re.search(r"(?m)^[ \t]*\.DATA\.L[ \t]+" + re.escape(name) + r"[ \t\r]*$", pool[1]):
            raise ValueError(f"texture setter lost compiler literal: {name}")
    return ("          .EXPORT     _njSetkmTextureNum\n"
            + "".join(f"          .IMPORT     {key}\n" for key in reads if key.startswith("_"))
            + "          .SECTION    P,CODE,ALIGN=4\n" + "\n".join(lines) + "\n"
            + "".join("          .SECTION    " + section + ",DATA,ALIGN=4\n"
                      + "".join(f"          .DATA.L     {key}\n"
                                for key,(group,slot) in reads.items() if group == section)
                      for section in ("TP", "TLIT"))
            + "          .END\n")


def native_vertex_cached_texture(source, sections):
    """Reschedule the compiler cache setter around the native pool island."""
    a=source.index('\n_njSetkmTextureNumCachedUS:');z=source.index('\n_njStartVertexTexOpaqueCachedUS:',a) if '\n_njStartVertexTexOpaqueCachedUS:' in source else source.index('\n_njSetkmTextureNumG:',a)
    body=source[a:z]
    templates=[];lits=[]
    for l in body.splitlines():
     a=l.partition(';')[0].strip()
     if not a or a.endswith(':') or a.startswith('.'):continue
     templates.append(' '.join(a.split()))
     lits.append(l.partition(';')[2].strip())
    if len(templates)!=31 or templates[29:]!=['RTS','NOP']:
        raise ValueError("cached texture setter compiler schedule changed")
    expected={0:"__nj_current_texlist",6:"H'00000008+__nj_parameterkm_",9:"_nj_us_cached_tsp",
              14:"H'001FFFFF",16:"H'00100000",26:"_nj_us_cached_texture"}
    if any(lits[i]!=k for i,k in expected.items()):
        raise ValueError("cached texture setter compiler literal inventory changed")
    if any(not re.search(r"(?m)^"+x+r":[^\n]*\n[ \t]*\.RES\.L[ \t]+1[ \t\r]*$",source)
           for x in ("_nj_us_cached_tsp","_nj_us_cached_texture")):
        raise ValueError("cached texture state is not compiler-emitted BSS")
    # Reschedule and reallocate the compiler's operations for the native live values:
    # texture in R4, pending TSP in R5, upper limit in R3, and mask in R1.
    rows=[
     (0,{3:2}),(1,{2:1}),(2,{}),(3,{3:2,5:3}),(4,{2:1}),(5,{}),
     (6,{2:1}),(7,{5:3}),(11,{2:1,4:5}),(-1,{}),(14,{2:1}),
     (12,{5:4}),(8,{1:3}),(13,{1:3,4:5}),(16,{1:3}),(15,{5:4}),
     (9,{3:2}),(17,{}),(18,{4:5}),(19,{4:5,3:2}),(20,{5:4}),
     (21,{2:1}),(22,{1:3,2:1}),(23,{}),(24,{}),(25,{})]
    p=sections["P"][0]
    lit={0:0x8c606b40,6:sections['TPLIT'][0],14:0x8c606b4c,16:0x8c606b50,9:sections['TPLIT'][0]+4,26:sections['TEXLIT'][0]}
    def emit(rows,p):
     out=[]
     for j,(i,mp) in enumerate(rows):
      if i==-1:
       assert templates[10]=='ADD R4,R5'
       op='ADD R3,R4'
      else:
       op=re.sub(r'\bR(\d+)\b',lambda x:'R'+str(mp.get(int(x[1]),int(x[1]))),templates[i])
      if i==23:
       op='BF CACHED_OK'
      if i in lit:
       dest=lit[i];reg=op.split(',')[-1]; distance=dest-(((p+2*j)&~3)+4)
       assert distance%4==0 and 0<=distance<=1020, (i,distance)
       op=f'MOV.L @({distance},PC),{reg}'
      out.append('          '+op)
     return '\n'.join(out)+'\n'
    return ('''          .EXPORT _njSetkmTextureNumCachedUS
              .EXPORT _nj_us_cached_tsp
              .EXPORT _nj_us_cached_texture
              .IMPORT __nj_parameterkm_
              .SECTION P,CODE,ALIGN=4
    _njSetkmTextureNumCachedUS:
    CACHED_OK .EQU _njSetkmTextureNumCachedUS+{success}
    '''.format(success=0x8c606b5c-p)+emit(rows,p)+'''          .SECTION TPLIT,DATA,ALIGN=4
              .DATA.L __nj_parameterkm_+8
              .DATA.L _nj_us_cached_tsp
              .SECTION TEXLIT,DATA,ALIGN=4
              .DATA.L _nj_us_cached_texture
              .SECTION B,DATA,ALIGN=4
    _nj_us_cached_tsp:
              .RES.L 1
    _nj_us_cached_texture:
              .RES.L 1
              .END
    ''').replace("\n    ", "\n")


def native_intensity_vertex_headers(text, sections):
    """Relocate the compiler's intensity headers to the two native pools."""
    group0 = ("__nj_parameterkm_", "H'FC000000", "__nj_sq_base_",
              "H'FF000038", "H'FF00003C", "H'03FFFFFF", "H'E0000000",
              "H'03EFFFFF", "H'94000000", "H'F8FFFFFF", "H'04000000",
              "__nj_listtype_", "H'20080000")
    group1 = group0[:8] + ("H'20080000", "__nj_listtype_",
                          "_nj_us_cached_texture", "_nj_us_cached_tsp")
    rows = (
        ("V0", "L0", 0, ("_njStartVertexTexPunchIntens",
                        "_njStartVertexTexPunchIntensH",
                        "_njStartVertexNonTexOpaqueIntens",
                        "_njStartVertexNonTexOpaqueIntensHUS",
                        "_njStartVertexNonTexTransIntens",
                        "_njStartVertexNonTexTransIntensHUS")),
        ("V2", "L1", 0, ("_njStartVertexTexOpaqueIntens",
                         "_njStartVertexTexOpaqueIntensHCachedUS",
                         "_njStartVertexTexTransIntens",
                         "_njStartVertexTexTransIntensHCachedUS",
                         "_njStartVertexTexOpaqueIntensH")),
        ("V5", "L2", 0, ("_njStartVertexTexTransIntensH", "_njStartOpaqueSpriteUS",
                        "_njStartOpaqueTextureSpriteUS", "_njStartTransTextureSpriteUS")),
        ("V6", "L2", 0, ("_njStartModifier", "_njStartTransModifier", "_njEndModifier",
                        "_njEndModifierAlternateUS")),
        ("V7", "L2", 0, ("_njEndVertex",)),
    )
    literals = {"L0": group0, "L1": group1, "L2": group0[:7] + ("__nj_listtype_",),
                "L3": ("H'00030000", "H'81000000", "H'20000000", "H'81000040", "H'40000000"),
                "L4": ("H'03EFFFFF", "H'20080000", "H'00030080", "H'A0800000",
                       "H'A0800009", "H'00100000", "H'A2800009")}
    loads = re.compile(r"^\s*MOV\.L\s+(L\d+)(?:\+(\d+))?,R(\d+)\s*;\s*(\S+)")
    pools = {}

    def lookup(label, offset):
        if label not in pools:
            region = re.search(r"(?m)^" + label + r":[^\n]*\n"
                r"((?:[ \t]*\.(?:RES|DATA)\.[WL][^\n]*\n)+)", text)
            if not region:
                raise ValueError(f"intensity compiler pool moved: {label}")
            index, cells = 0, {}
            for op, kind, value in re.findall(
                    r"\.(RES|DATA)\.([WL])[ \t]+([^\r\n]+)", region[1]):
                value = value.strip()
                size = 4 if kind == "L" else 2
                if op == "DATA":
                    cells[index] = value
                else:
                    size *= int(value)
                index += size
            pools[label] = cells
        return pools[label].get(offset)

    lines = [f"          .EXPORT     {name}" for _, _, _, names in rows for name in names]
    lines.extend("          .IMPORT     " + name for name in
                 sorted({n for n in group0 + group1 if n.startswith("_")}))
    for code, pool, shim, names in rows:
        lines.append(f"          .SECTION    {code},CODE,ALIGN=4")
        if shim:
            lines.append("          .RES.W 1")
        start, size = sections[code]
        pc = start + shim
        for name in names:
            body = re.search(r"(?m)^" + name + r":[^\n]*\n"
                             r"(.*?^[ \t]*RTS[ \t]*\r?\n[^\n]*\n)", text, re.S | re.M)
            if not body:
                raise ValueError(f"intensity header missing or split: {name}")
            lines.append(name + ":")
            emitted = [line for line in body[1].splitlines()
                       if line.partition(";")[0].strip()]
            if name == "_njStartVertexNonTexTransIntensHUS":
                # Reload the TSP at each native store; the intervening word
                # is still left untouched.
                if (emitted[46].split() != ["MOV.L", "@(8,R14),R4"]
                        or emitted[48].split() != ["MOV.L", "R4,@-R6"]
                        or emitted[50].split() != ["MOV.L", "R4,@-R6"]):
                    raise ValueError("native translucent high TSP writes changed")
                emitted[46] = emitted[46].replace(",R4", ",R3")
                emitted[48] = emitted[48].replace("R4,", "R3,")
                emitted[50] = emitted[50].replace("R4,", "R3,")
                emitted.insert(49, emitted[46])
            if name == "_njStartVertexTexOpaqueIntensHCachedUS":
                if "03EFFFFF" not in emitted[50] or "20080000" not in emitted[53]:
                    raise ValueError("cached high intensity mask allocation changed")
                for i in (50, 53, 54, 55, 60, 61, 62):
                    emitted[i] = re.sub(r"\bR([45])\b",
                        lambda m: "R5" if m[1] == "4" else "R4", emitted[i])
            if name in ("_njStartOpaqueSpriteUS", "_njStartOpaqueTextureSpriteUS",
                        "_njStartTransTextureSpriteUS"):
                if (len(emitted) not in (43, 44, 45)
                        or " ".join(emitted[1].split()) != "MOV #28,R7"
                        or "__nj_parameterkm_" not in emitted[0]
                        or "__nj_listtype_" not in emitted[-7]):
                    raise ValueError("native sprite compiler register lifetime changed")
                # R7 holds the Ninja context and R6 the queue area.
                emitted = [re.sub(r"\bR([67])\b",
                           lambda m: "R7" if m[1] == "6" else "R6", line)
                           for line in emitted]
                if name == "_njStartOpaqueSpriteUS":
                    if not all(word in emitted[i] for i, word in
                               ((2, "FC000000"), (4, "__nj_sq_base_"), (12, "03FFFFFF"),
                                (18, "03EFFFFF"), (20, "20080000"))):
                        raise ValueError("opaque sprite address setup changed")
                    # Move the independent masks and register loads around the
                    # square queue address setup, keeping both QACR writes ordered.
                    for i in (2, 4, 7, 10):
                        emitted[i] = re.sub(r"\bR([23])\b",
                                     lambda m: "R3" if m[1] == "2" else "R2", emitted[i])
                    if "FF000038" not in emitted[8] or " ".join(emitted[14].split()) != "MOV.L R6,@R1":
                        raise ValueError("opaque sprite QACR0 allocation changed")
                    emitted[8] = emitted[8].replace(",R1", ",R0")
                    emitted[14] = emitted[14].replace("@R1", "@R0")
                    setup = (0, 1, 2, 3, 4, 5, 6, 9, 16, 7, 11, 10, 13, 12, 8, 15,
                             20, 14, 19, 17, 21, 18)
                    emitted[:22] = [emitted[i] for i in setup]
                # Compute the list pointer before loading its destination, and
                # advance the queue after storing the pointer.
                i = len(emitted) - 7
                emitted[i], emitted[i+1] = emitted[i+1], emitted[i]
                emitted[i+3], emitted[i+4] = emitted[i+4], emitted[i+3]
            for line in emitted:
                codeword = line.partition(";")[0].rstrip()
                if not codeword.strip():
                    continue
                if match := loads.match(line):
                    label, offset, reg, word = match.groups()
                    candidates = (pool, "L3", "L4") if pool == "L2" else (pool,)
                    resolved_pool = next((p for p in candidates if word in literals[p]), None)
                    if lookup(label, int(offset or 0)) != word or resolved_pool is None:
                        raise ValueError(f"{name}: unexpected compiler literal {label}+{offset}: {word}")
                    addr = sections[resolved_pool][0] + 4 * literals[resolved_pool].index(word)
                    distance = addr - ((pc & ~3) + 4)
                    if distance % 4 or not 0 <= distance <= 1020:
                        raise ValueError(f"{name}: native intensity pool exceeds reach")
                    codeword = f"          MOV.L       @({distance},PC),R{reg}"
                elif re.search(r"\bL\d+\b", codeword) or codeword.lstrip().startswith("."):
                    raise ValueError(f"{name}: unexpected non-instruction in intensity header")
                lines.append(codeword)
                pc += 2
        if pc != start + size:
            raise ValueError(f"{code}: unexpected intensity header code length")
    for pool, words in literals.items():
        if sections[pool][1] != 4 * len(words):
            raise ValueError(f"{pool}: unexpected intensity table length")
        lines.append(f"          .SECTION    {pool},DATA,ALIGN=4")
        lines += ["          .DATA.L     " + word for word in words]
    return "\n".join(lines + ["          .END", ""])


def native_km_color_modes(text, sections):
    """Attach Ninja color setters to their native shared texture pool."""
    names = ("_njSetkmColorMode", "_njSetkmColorModeForcedShadowUS")
    words = ("H'0400", "H'1000", "H'0080", "H'FF7F", "H'00C0")
    longs = ("H'FDFFFF00", "H'FFE7FFFF", "H'020000FF", "H'00180000",
             "__nj_control_3d_flag_", "H'02100000", "__nj_color_mode_")
    lines = ["          .EXPORT     " + n for n in names]
    lines += ["          .IMPORT     " + n for n in longs if n.startswith("_")]
    lines += ["          .SECTION    P,CODE,ALIGN=4"]
    load = re.compile(r"^\s*MOV\.([WL])\s+(L\d+)(?:\+(\d+))?,R(\d+)\s*;\s*(\S+)")
    pc, size = sections["P"]
    stop = pc + size
    for name in names:
        body = re.search(r"(?m)^" + name + r":[^\n]*\n"
                         r"(.*?^[ \t]*RTS[ \t]*\r?\n[^\n]*\n)", text, re.S | re.M)
        if not body:
            raise ValueError("missing compiler color mode body: " + name)
        lines.append(name + ":")
        emitted = body[1].splitlines()
        if name == "_njSetkmColorModeForcedShadowUS":
            # The independent TSP mask and ISP load are reversed in the native schedule.
            schedule = [i for i, line in enumerate(emitted)
                        if " ".join(line.split()) == "MOV.L @(4,R0),R7"]
            if len(schedule) != 1 or " ".join(emitted[schedule[0]+1].split()) != "AND R2,R6":
                raise ValueError("forced-shadow compiler schedule changed")
            i = schedule[0]
            emitted[i], emitted[i+1] = emitted[i+1], emitted[i]
        for line in emitted:
            op = line.partition(";")[0].rstrip()
            if not op.strip():
                continue
            if match := load.match(line):
                kind, lab, off, reg, word = match.groups()
                if not re.search(r"(?m)^"+lab+r":", text):
                    raise ValueError("missing compiler color mode literal")
                width, pool, values = (2, "CMW", words) if kind == "W" else (4, "CML", longs)
                # The texture setter already owns the first shared longword.
                addr = (sections[pool][0] - 4 if word == "__nj_parameterkm_"
                        else sections[pool][0] + width * values.index(word))
                relative = addr - ((pc + 4) & ~(width - 1))
                if relative % width or not 0 <= relative <= width * 255:
                    raise ValueError("color mode literal outside PC range")
                op = f"          MOV.{kind}       @({relative},PC),R{reg}"
            lines.append(op)
            if not op.endswith(":"):
                pc += 2
    if pc != stop:
        raise ValueError("color mode code size changed")
    for pool, kind, width, values in (("CMW", "W", 2, words), ("CML", "L", 4, longs)):
        if sections[pool][1] != width * len(values):
            raise ValueError("color mode pool size changed")
        lines.append(f"          .SECTION    {pool},DATA,ALIGN=4")
        lines += [f"          .DATA.{kind}     " + n for n in values]
    return "\n".join(lines + ["          .END", ""])


def native_km_parameter_tail(text, sections):
    """Link successive compiled Ninja texture and polygon setters at native PCs."""
    groups = {
        'T0': (('_njSetkmTextureNumG', 162, {'__nj_current_texture': 2355129504, '__nj_texmemsize': 2355129500, '__nj_texmemlist': 2355129492, '_njSearchTexList': 2355129496, '__nj_current_texture_bank': 2355129508, '__nj_parameterkm_': 2355129512, "H'001FFFFF": 2355129516, "H'00100000": 2355129520}), ('_njSetkmTextureMemList', 78, {'__nj_texmemlist': 2355129492, '__nj_current_texture_bank': 2355129508, '__nj_parameterkm_': 2355129512, '__nj_current_texture': 2355129504, "H'001FFFFF": 2355129516, "H'00100000": 2355129520}), ('_njSetkmModelAttr', 18, {'__nj_parameterkm_': 2355129512, "H'FC07FF00": 2355129528, "H'03F800FF": 2355129524}), ('_njZBufferkmMode', 38, {'__nj_parameterkm_': 2355129512, "H'FBFFFFFF": 2355129532, "H'04000000": 2355129536})),
        'T1': (('_njMipmapkmAdjust', 14, {'__nj_parameterkm_': 2355129772, "H'F0FF": 2355129764}), ('_njTextureFilterkmMode', 14, {'__nj_parameterkm_': 2355129772, "H'9FFF": 2355129766}), ('_njSuperSamplekmMode', 38, {'__nj_parameterkm_': 2355129772, "H'1000": 2355129768, "H'EFFF": 2355129770}), ('_njTextureClampkmMode', 14, {'__nj_parameterkm_': 2355129772, "H'FFFE7FFF": 2355129776}), ('_njTextureFlipkmMode', 14, {'__nj_parameterkm_': 2355129772, "H'FFF9FFFF": 2355129780}), ('_njkmPolygonCullingSize', 6, {'_kmSetCullingRegister': 2355129784}), ('_njPolygonCullingkmMode', 14, {'__nj_parameterkm_': 2355129772, "H'E7FFFFFF": 2355129788}), ('_njColorBlendingkmMode', 48, {'__nj_parameterkm_': 2355129772, "H'03FFFFFF": 2355129792, "H'1FFFFFFF": 2355129796, "H'E0000000": 2355129800, "H'E3FFFFFF": 2355129804, "H'1C000000": 2355129808}), ('_njSpecularkmMode', 36, {'__nj_parameterkm_': 2355129772}), ('_njAlphakmMode', 26, {'__nj_parameterkm_': 2355129772, "H'00100000": 2355129812})),
        'T3': (('_njAlphakmModeTail', 12, {"H'FFEFFFFF": 2355130068}), ('_njIgnoreTextureAlphakmMode', 38, {'__nj_parameterkm_': 2355130072, "H'00080000": 2355130076, "H'FFF7FFFF": 2355130080}), ('_njTextureShadingkmMode', 14, {'__nj_parameterkm_': 2355130072, "H'FF3F": 2355130060}), ('_njSetkmCnkTextureNum', 138, {'__nj_parameterkm_': 2355130072, '__nj_current_texlist': 2355130084, "H'FFFF1FFF": 2355130088, '__nj_texglobal_color_': 2355130092, '__nj_current_texture': 2355130096, '__nj_current_texture_bank': 2355130100, "H'FFF820FF": 2355130104, "H'0000F000": 2355130108, "H'0F00": 2355130062, "H'2000": 2355130064, "H'4000": 2355130066}), ('_njSetkmCnkBlendMode', 36, {'__nj_parameterkm_': 2355130072, "H'03FFFFFF": 2355130112, "H'00008000": 2355130116, '__nj_control_3d_flag_': 2355130120, '_nj_us_chunk_blend_override': 2355130124, "H'FC000000": 2355130128}), ('_njSetCnkBlendOverrideUS', 6, {'_nj_us_chunk_blend_override': 2355130124})),
    }
    pools = {
        'K0': (4, ('__nj_texmemlist', '_njSearchTexList', '__nj_texmemsize', '__nj_current_texture', '__nj_current_texture_bank', '__nj_parameterkm_', "H'001FFFFF", "H'00100000", "H'03F800FF", "H'FC07FF00", "H'FBFFFFFF", "H'04000000")),
        'K1': (2, ("H'F0FF", "H'9FFF", "H'1000", "H'EFFF")),
        'K2': (4, ('__nj_parameterkm_', "H'FFFE7FFF", "H'FFF9FFFF", '_kmSetCullingRegister', "H'E7FFFFFF", "H'03FFFFFF", "H'1FFFFFFF", "H'E0000000", "H'E3FFFFFF", "H'1C000000", "H'00100000")),
        'K5': (4, ("H'FFEFFFFF",)),
        'K3': (2, ("H'FF3F", "H'0F00", "H'2000", "H'4000")),
        'K4': (4, ('__nj_parameterkm_', "H'00080000", "H'FFF7FFFF", '__nj_current_texlist', "H'FFFF1FFF", '__nj_texglobal_color_', '__nj_current_texture', '__nj_current_texture_bank', "H'FFF820FF", "H'0000F000", "H'03FFFFFF", "H'00008000", '__nj_control_3d_flag_', '_nj_us_chunk_blend_override', "H'FC000000")),
    }
    load = re.compile(r"^\s*MOV\.([WL])\s+(L\d+)(?:\+(\d+))?,R(\d+)\s*;\s*(\S+)")
    lines = []
    for _, names in groups.items():
        lines.extend("          .EXPORT     " + name for name, _, _ in names
                     if name != "_njAlphakmModeTail")
    imports = {v for _, vals in pools.values() for v in vals if v.startswith("_")}
    imports.remove("_nj_us_chunk_blend_override")
    lines.extend("          .IMPORT     " + name for name in sorted(imports))
    if not re.search(r"(?m)^_nj_us_chunk_blend_override:[^\n]*\n[ \t]*\.RES\.L[ \t]+1\b", text):
        raise ValueError("compiler did not emit the chunk blend override state")
    lines.extend(("          .EXPORT     _nj_us_chunk_blend_override",
                  "          .SECTION    B,DATA,ALIGN=4",
                  "_nj_us_chunk_blend_override:",
                  "          .RES.L      1"))
    for label, names in groups.items():
        lines.append(f"          .SECTION    {label},CODE,ALIGN=4")
        pc, total = sections[label]
        end = pc + total
        if label == "T0":
            # The cached setter's cold branch shares this unaligned boundary.
            cached = re.search(r"(?ms)^_njSetkmTextureNumCachedUS:.*?(?=^_njStartVertexTexOpaqueCachedUS:)", text)
            tail = [line.partition(";")[0].strip() for line in cached[0].splitlines()
                    if line.startswith(" ") and not line.lstrip().startswith((".", ";"))]
            tail = [v for v in tail if v][-5:]
            if (len(tail) != 5 or tail[-2:] != ["RTS", "NOP"]
                    or "_nj_us_cached_texture" not in cached[0].split(tail[0], 1)[1].splitlines()[0]):
                raise ValueError("cached setter success block changed")
            dest = 0x8c606c90  # TEXLIT in the cached setter's separate data section
            rel = dest - ((pc & ~3) + 4)
            lines.append(f"          MOV.L       @({rel},PC),R3")
            lines.extend("          " + op for op in tail[1:])
            pc += 10
        for name, size, refs in names:
            origin = "_njAlphakmMode" if name == "_njAlphakmModeTail" else name
            body = re.search(r"(?m)^" + origin + r":[^\n]*\n", text)
            if not body:
                raise ValueError("missing compiler setter: " + name)
            start = pc
            source = re.split(r"(?m)^_\w+:", text[body.end():], maxsplit=1)[0].splitlines()
            if name != "_njAlphakmModeTail":
                lines.append(name + ":")
            if name in ("_njAlphakmMode", "_njAlphakmModeTail"):
                # The original compiler splits the switch around its shared pool.
                if name == "_njAlphakmMode":
                    tail = next(i for i, line in enumerate(source) if re.match(r"^L\d+:",line)
                                and ".DATA.W" in source[i+1])
                    source = source[:tail]
                    changed=[]
                    for line in source:
                        branch=re.search(r"\b(BT|BRA)\s+(L\d+)",line)
                        if branch:
                            target=branch[2]
                            if not any(l.startswith(target+":") for l in source):
                                target="NJAOFF" if branch[1]=="BT" else "NJAEND"
                                line=line.replace(branch[2],target)
                        changed.append(line)
                    source=changed
                    lines.extend(("NJAOFF .EQU _njAlphakmMode+78", "NJAEND .EQU _njAlphakmMode+86"))
                else:
                    tail=next(i for i,line in enumerate(source) if "H'FFEFFFFF" in line and "MOV.L" in line)
                    source=source[tail-1:]
            if name == "_njColorBlendingkmMode":
                # Expand compiler tail-sharing into the native split decision tree.
                ops=[line for line in source if re.match(r"^\s+[A-Z]",line)]
                clean=[" ".join(line.partition(";")[0].split()) for line in ops]
                if (len(ops)!=23 or clean[7]!="AND R1,R6" or clean[12]!="AND R2,R5"
                        or clean[13]!="AND R3,R6" or clean[15]!="OR R5,R6"
                        or clean[21:]!=["RTS","MOV.L R6,@(8,R7)"]):
                    raise ValueError("blend compiler schedule changed")
                source=(ops[:3]+["          BT/S      TONE_COLOR"]+ops[4:6]+[ops[7],ops[15],
                        "          BRA       TBLEND_END",ops[22],"TONE_COLOR:",ops[8],
                        "          BF        TDEST_COLOR",ops[10],ops[11],
                        "          BRA       TBLEND_MASK",ops[13],"TDEST_COLOR:",
                        ops[17],ops[16],ops[19],"TBLEND_MASK:",ops[12],ops[20],ops[22],
                        "TBLEND_END:",ops[21],"          NOP"])
            pending = []
            for line in source:
                if re.match(r"^_\w+:",line):
                    break
                op = line.partition(";")[0].rstrip()
                if not op.strip():
                    continue
                if op.endswith(":"):
                    pending.append(op)
                    continue
                if op.lstrip().startswith("."):
                    pending.clear()
                    continue
                if pc == start+size:
                    raise ValueError("compiler emitted additional setter instructions: " + name)
                lines.extend(pending)
                pending.clear()
                if match := load.match(line):
                    kind, lab, off, reg, value = match.groups()
                    width = 2 if kind == "W" else 4
                    native = refs[value]
                    rel = native - ((pc + 4) & ~(width - 1))
                    if rel % width or not 0 <= rel <= width * 255:
                        raise ValueError("Ninja setter literal out of reach")
                    op = f"          MOV.{kind}       @({rel},PC),R{reg}"
                lines.append(op)
                pc += 2
            if pc != start+size:
                raise ValueError("compiler setter length changed: " + name)
        if pc != end:
            raise ValueError("Ninja setter section layout changed")
    for label, (width, words) in pools.items():
        if sections[label][1] != len(words)*width:
            raise ValueError("Ninja setter pool layout changed")
        lines.append(f"          .SECTION    {label},DATA,ALIGN=4")
        kind = "W" if width == 2 else "L"
        lines.extend(f"          .DATA.{kind}     {value}" for value in words)
    return "\n".join(lines + ["          .END", ""])


def native_lighting_packed_vertex(t):
    """Reschedule compiler-emitted color packs for the native register lifetimes."""
    def replace(old,new):
        nonlocal t
        if t.count(old)!=1:raise ValueError((old,t.count(old)))
        t=t.replace(old,new,1)
    def stretch(a,z,mp):
        nonlocal t
        x=t.index(a);y=t.index(z,x+len(a))
        t=t[:x]+re.sub(r'\bR(?:'+('|'.join(str(k) for k in mp))+r')\b',lambda w:'R'+str(mp[int(w[0][1:])]),t[x:y])+t[y:]
    replace('          MOV.L       R12,@-R15\n          STS.L','          MOV.L       R12,@-R15\n          MOV.L       R11,@-R15\n          STS.L')
    replace('          MOV         R4,R12\n','          MOV         R4,R11\n')
    replace('          MOV.L       @R12,R4\n','          MOV.L       @R11,R4\n')
    stretch('          MOV.L       @R14,R5\n','          MOV         R12,R13\n',{5:12,7:13,13:7})
    replace('          CMP/HI      R4,R13\n          BF          L1051\n','          CMP/HI      R4,R13\n          BF/S        L1051\n          MOV         #0,R5\n')
    replace('''          MOV         R12,R13
          ADD         #4,R13
          MOV.L       R5,@R12
''','''          MOV.L       R12,@R11
          MOV         R11,R12
          ADD         #4,R12
''')
    stretch('          MOV.L       @R14,R7\n          MOV.L       R13,@R15\n','          BRA         L1095\n',{7:13,13:12,5:6})
    stretch('L1055:', 'L1057:', {5: 6, 6: 7, 7: 13, 13: 12})
    replace('''          EXTU.B      R12,R12
          CMP/PZ      R12
''','''          EXTU.B      R12,R14
          CMP/PZ      R14
''')
    replace('          LDS         R12,FPUL\n','          LDS         R14,FPUL\n')
    stretch('L1057:','          ADD         #52,R15\n',{5:6,6:7,7:14})
    # The specular blue value has its own register, while the multiplier pointer
    # is still live in R13 during its final load.
    marker=t.index('L1057:')
    s=t[marker:];z=s.index('          FTRC        FR1,FPUL')
    s=s[:z].replace('@(R0,R14),FR1','@(R0,R13),FR1')+s[z:]
    t=t[:marker]+s
    replace('          LDS.L       @R15+,PR\n          MOV.L       @R15+,R12\n','          LDS.L       @R15+,PR\n          MOV.L       @R15+,R11\n          MOV.L       @R15+,R12\n')
    return t


def model_point_loops(text):
    """Keep the point loops through _njCalcModel and their own storage."""
    p,stop,d=(re.search(x,text,re.M) for x in (
        r'^[ \t]*\.SECTION[ \t]+P,CODE,ALIGN=4[ \t]*$',
        r'^L[0-9]+:[ \t]*; function: model_draw_noop[ \t]*$',
        r'^[ \t]*\.SECTION[ \t]+D,DATA,ALIGN=4[ \t]*$'))
    if not (p and stop and d and p.start() < stop.start() < d.start()):
        raise ValueError('unexpected Ninja point-loop assembly boundaries')
    code=text[p.start():stop.start()]
    storage=text[d.start():]
    directives=r'^[ \t]*\.(IMPORT|EXPORT)[ \t]+(\w+)[ \t]*\n'
    declarations=dict((n,op) for op,n in re.findall(directives,text[:p.start()]+code,re.M))
    retained=re.sub(directives,'',code,flags=re.M)+storage
    tokens=set(re.findall(r'\b[_A-Za-z]\w*\b', re.sub(r';[^\n]*','',retained)))
    defs=set(re.findall(r'^(\w+):',retained,re.M))
    active=[f'          .{op:<10} {n}\n' for n,op in declarations.items()
            if (n in defs if op=='EXPORT' else n in tokens)]
    return ''.join(active)+retained

def model_render_sections(text):
    """Keep real point and renderer code groups at their independently known starts."""
    function=r"(?m)^([_A-Za-z]\w*):[ \t]*; function: (\w+)[^\n]*\n"
    items={m[2]:m.start() for m in re.finditer(function,text)}
    windows=(
        ("model_draw_noop","model_clip_smooth_tex_triangle"),
        ("model_clip_smooth_triangle","model_draw_smooth_strips_cull"),
        ("model_pack_argb","model_clip_constant_tex_triangle"),
    )
    chunks=[]
    for i,(name,end) in enumerate(windows):
        lo,hi=items[name],items[end]
        if lo>=hi:raise ValueError("unexpected Ninja render function ordering")
        chunks.append(f"          .SECTION    U{i},CODE,ALIGN=4\n"+text[lo:hi])
    pool=re.search(r"(?ms)^L7025:[^\n]*\n(?:[ \t]+\.(?:RES\.W|DATA\.L)[^\n]*\n)+(?=L6911:)",text)
    if pool is None:raise ValueError("missing smooth strip literal pool")
    chunks.append("          .SECTION    U3,CODE,ALIGN=4\n          .RES.W      1\n"+pool[0])
    decl=r"(?m)^[ \t]*\.(IMPORT|EXPORT)[ \t]+(\w+)[ \t]*\n"
    prefix=re.sub(r"(?m)^[ \t]*\.END[ \t]*\n?$","",model_point_loops(text))
    body=re.sub(decl,"",prefix+"".join(chunks))
    owned=set(re.findall(r"(?m)^(\w+):",body))
    tokens=set(re.findall(r"\b[_A-Za-z]\w*\b",re.sub(r";[^\n]*","",body)))
    outside={k for k in tokens-owned if re.fullmatch(r"L\d+",k)}
    if outside:raise ValueError(f"unresolved Ninja render labels: {sorted(outside)}")
    decls={n:op for op,n in re.findall(decl,text)}
    return "".join(f"          .{op:<10} {n}\n" for n,op in decls.items()
                   if (n in owned if op=="EXPORT" else n in tokens))+body+"          .END\n"


def append_ninja_render_units(text, base, units, imports):
    """Emit selected whole compiler functions with independently resolved labels."""
    items = list(re.finditer(r"(?m)^([_A-Za-z]\w*):[ \t]*; function: (\w+)[^\n]*\n", text))
    data = re.search(r"(?m)^[ \t]*\.SECTION[ \t]+D,DATA,ALIGN=4", text)
    if data is None:
        raise ValueError("missing Ninja model data boundary")
    ranges = {m[2]: (m.start(), items[i + 1].start() if i + 1 < len(items) else data.start())
              for i, m in enumerate(items)}
    directive = r"(?m)^[ \t]*\.(IMPORT|EXPORT)[ \t]+(\w+)[ \t]*\n"
    global_names = {n: op for op, n in re.findall(directive, text)}
    declarations = {n: op for op, n in re.findall(directive, base)}
    body = re.sub(directive, "", re.sub(r"(?m)^[ \t]*\.END[ \t]*\n?$", "", base))
    chosen = set()
    for section, function, halfword in units:
        if not re.fullmatch(r"V[0-9A-F]+", section) or type(halfword) is not bool or function in chosen:
            raise ValueError("invalid Ninja render unit")
        chosen.add(function)
        start, end = ranges[function]
        unit = re.sub(directive, "", text[start:end])
        local = set(re.findall(r"(?m)^(\w+):", unit))
        tokens = set(re.findall(r"\b[_A-Za-z]\w*\b", re.sub(r";[^\n]*", "", unit)))
        for name in sorted(tokens):
            if name not in local and re.fullmatch(r"L\d+", name):
                external = "_us_njmodel_" + name
                unit = re.sub(r"\b"+name+r"\b", external, unit)
                declarations[external] = "IMPORT"
            if name in global_names:
                op = global_names[name]
                if op == "IMPORT" or name in local:
                    declarations[name] = op
                elif name in imports:
                    declarations.setdefault(name, "IMPORT")
        body += f"          .SECTION    {section},CODE,ALIGN=4\n"
        if halfword:
            body += "          .RES.W      1\n"
        body += unit
    header = "".join(f"          .{op:<10} {n}\n" for n, op in declarations.items())
    return header + body + "          .END\n"


def smooth_culled_strip(text):
    """Keep the US paired culling-coordinate register allocation."""
    head = text.index("L1181:")
    tail = text.index("L1241:", head)
    body = text[head:tail]
    # Move both surviving coordinates together (before normal/cull products)
    # and also keep the same assignment when advancing the strip window.
    start, middle, end = (body.index(label + ":") for label in ("L5575", "L7027", "L5582"))
    left = body[start:middle]
    for old, new in (
        ("@(R0,R9),FR5", "@(R0,R9),FR4"),
        ("@(R0,R9),FR4", "@(R0,R9),FR5"),
        ("FR5,FR3", "FR4,FR3"),
        ("FR4,FR2", "FR5,FR2"),
    ):
        if left.count(old) != (2 if old == "@(R0,R9),FR4" else 1):
            raise ValueError(f"unexpected Ninja smooth cull coordinates: {old}")
        if old == "@(R0,R9),FR4":
            pos = left.index(old, left.index("MOV         #8,R0"))
            left = left[:pos] + left[pos:].replace(old, new, 1)
        else:
            left = left.replace(old, new, 1)
    right = body[end:]
    for old, new in (("FR13,FR5", "FR13,FR4"), ("FR14,FR4", "FR14,FR5")):
        if right.count(old) != 1:
            raise ValueError(f"unexpected Ninja smooth cull advance: {old}")
        right = right.replace(old, new)
    body = body[:start] + left + body[middle:end] + right
    body = re.sub(r"(?m)^([ \t]*)\.RES\.W[ \t]+1[ \t]*$", r"\1.DATA.W     0", body)
    body = re.sub(r"\bL1181\b", "_us_njmodel_L1181", body)
    return re.sub(r"\bL7029\b", "_us_njmodel_L7029", body)


def extend_smooth_cull(text, base):
    """Replace the already checked pool section with its entire native function."""
    at = base.index("          .SECTION    U3,CODE,ALIGN=4\n")
    end = base.index("          .SECTION", at + 1)
    body = ("          .SECTION    PSTRIP,CODE,ALIGN=4\n" + smooth_culled_strip(text))
    base = base[:at] + body + base[end:]
    base, n = re.subn(r"(?m)^[ \t]*\.IMPORT[ \t]+_us_njmodel_L1181[ \t]*$", "", base)
    if n != 1:
        raise ValueError("unexpected Ninja smooth cull dispatcher")
    return ("          .EXPORT     _us_njmodel_L1181\n"
            "          .IMPORT     _us_njmodel_L7029\n" + base)


def fix_tex_all(label, part):
    assert label == 'L1241'
    def line(s):
        op, rest = s.split(' ',1) if ' ' in s else (s,'')
        return '          ' + op.ljust(12) + rest if rest else '          ' + op
    def sub(old, new):
        nonlocal part
        before = '\n'.join(map(line,old.split(';')))
        after = '\n'.join(map(line,new.split(';'))) if new else ''
        if not new: before += '\n'
        assert part.count(before) == 1, old
        part = part.replace(before,after)
    sub('FMOV.S FR14,@-R15','')
    sub('FMOV.S @R15+,FR14','')
    part=part.replace('          .ALIGN      4\n          .RES.W      1\nL7029:                            \n          .RES.W      1\n',
                      'L7029:\n          NOP\n',1)
    sub('MOVA L7033+4,R0','')
    sub('ADD R10,R3;MOV.L R3,@R15;ADD #-1,R10;FMOV.S @R0,FR15',
        'ADD R10,R3;ADD #-1,R10;MOV.L R3,@R15')
    sub('FMOV.S FR0,FR14','FMOV.S FR0,FR15')
    sub('FCMP/GT FR3,FR14','FCMP/GT FR3,FR15')
    sub('MOV R12,R5;MOV.W @R5+,R2;FMOV.S FR15,FR4;MOV R14,R4;LDS R2,FPUL;ADD #32,R4;ADD #4,R12;FLOAT FPUL,FR3;FMUL FR4,FR3;FMOV.S FR3,@R4;ADD #4,R4;MOV.W @R5,R3;LDS R3,FPUL;FLOAT FPUL,FR3;FMUL FR4,FR3;FMOV.S FR3,@R4;MOV R14,R4;ADD #32,R4',
        'MOV R12,R4;MOV.W @R4+,R2;MOVA NinjaTexUVScale,R0;MOV R14,R5;LDS R2,FPUL;ADD #32,R5;FMOV.S @R0,FR15;ADD #4,R12;FLOAT FPUL,FR3;FMOV.S FR15,FR4;FMUL FR4,FR3;FMOV.S FR3,@R5;ADD #4,R5;MOV.W @R4,R3;MOV R14,R4;ADD #32,R4;LDS R3,FPUL;FLOAT FPUL,FR3;FMUL FR4,FR3;FMOV.S FR3,@R5')
    sub('MOV R12,R4;MOV.W @R4+,R2;FMOV.S FR15,FR4;MOV R14,R5;LDS R2,FPUL;ADD #32,R5;ADD #4,R12;FLOAT FPUL,FR3;FMUL FR4,FR3;FMOV.S FR3,@R5;ADD #4,R5;MOV.W @R4,R3;MOV R14,R4;ADD #32,R4;LDS R3,FPUL;FLOAT FPUL,FR3;FMUL FR4,FR3;FMOV.S FR3,@R5',
        'MOV R12,R5;MOV.W @R5+,R2;FMOV.S FR15,FR4;MOV R14,R4;LDS R2,FPUL;ADD #32,R4;ADD #4,R12;FLOAT FPUL,FR3;FMUL FR4,FR3;FMOV.S FR3,@R4;ADD #4,R4;MOV.W @R5,R3;LDS R3,FPUL;FLOAT FPUL,FR3;FMUL FR4,FR3;FMOV.S FR3,@R4;MOV R14,R4;ADD #32,R4')
    part,n=re.subn(r"(L7033:[^\n]*\n(?:[^\n]*\n){2})          \.DATA\.L     H'3B800000\n", r'\1',part)
    assert n == 1
    part=part.replace('L6913:',"NinjaTexUVScale:\n          .DATA.L     H'3B800000\nL6913:",1)
    return re.sub(r'\bL7033\+(8|12|16|20|24)\b',lambda m:'L7033+'+str(int(m[1])-4),part)


def fix_tex_cull(label, part):
    assert label == 'L1277'
    # The UV multiplier and rolling cull coordinate share two saved registers.
    replacements=(
        ('@R0,FR14','@R0,FR12'),
        ('@(R0,R10),FR12','@(R0,R10),FR14'),
        ('FR12,FR2','FR14,FR2'),
        ('FR14,FR4','FR12,FR4'),
        ('FR12,FR5','FR14,FR5'),
        ('@(R0,R12),FR12','@(R0,R12),FR14'),
    )
    for old,new in replacements:
        assert old in part,old
        part=part.replace(old,new)
    def line(s):
        op, rest = s.split(' ',1) if ' ' in s else (s,'')
        return '          ' + op.ljust(12) + rest if rest else '          ' + op
    def sub(old,new):
        nonlocal part
        before='\n'.join(map(line,old.split(';')))
        after='\n'.join(map(line,new.split(';')))
        assert part.count(before)==1,old
        part=part.replace(before,after)
    part,n=re.subn(r"          \.ALIGN +4\n          \.RES\.W +1\nL7035:[^\n]*\n          \.RES\.W +1\n",
                   "\nL7035:\n",part)
    assert n==1
    part=re.sub(r'\bL7035\+(2|6|10|14|18|22|26|30|34)\b',lambda m:'L7035' +
        ('+'+str(int(m[1])-2) if int(m[1])>2 else ''),part)
    sub('MOV R14,R4;MOV.W @R4+,R2;FMOV.S FR12,FR4;MOV R10,R5;LDS R2,FPUL;ADD #32,R5;ADD #4,R14;FLOAT FPUL,FR3;FMUL FR4,FR3;FMOV.S FR3,@R5;ADD #4,R5;MOV.W @R4,R3;LDS R3,FPUL;FLOAT FPUL,FR3;FMUL FR4,FR3;BRA L5042;FMOV.S FR3,@R5',
        'MOV R14,R5;MOV.W @R5+,R2;FMOV.S FR12,FR4;MOV R10,R4;LDS R2,FPUL;ADD #32,R4;ADD #4,R14;FLOAT FPUL,FR3;FMUL FR4,FR3;FMOV.S FR3,@R4;MOV.W @R5,R3;LDS R3,FPUL;BRA NinjaFinishUV;ADD #4,R4')
    pool,n=re.subn(r"          \.ALIGN +4\nL7037:[^\n]*\n([ \t]+\.DATA\.W[^\n]+)\n          \.RES\.W +1\n",
                   "          .DATA.W     0\nL7037:\n"+r"\1\n",part)
    assert n==1
    part=re.sub(r'\bL7037\+(4|8|12|16|20)\b',lambda m:'L7037+'+str(int(m[1])-2),pool)
    sub('MOV R14,R4;MOV.W @R4+,R2;FMOV.S FR12,FR4;MOV R9,R5;LDS R2,FPUL;ADD #32,R5;ADD #4,R14;FLOAT FPUL,FR3;FMUL FR4,FR3;FMOV.S FR3,@R5;ADD #4,R5;MOV.W @R4,R3;MOV R9,R4;ADD #32,R4;LDS R3,FPUL;FLOAT FPUL,FR3;FMUL FR4,FR3;FMOV.S FR3,@R5',
        'MOV R14,R5;MOV.W @R5+,R2;FMOV.S FR12,FR4;MOV R9,R4;LDS R2,FPUL;ADD #32,R4;ADD #4,R14;FLOAT FPUL,FR3;FMUL FR4,FR3;FMOV.S FR3,@R4;ADD #4,R4;MOV.W @R5,R3;LDS R3,FPUL;FLOAT FPUL,FR3;FMUL FR4,FR3;FMOV.S FR3,@R4;MOV R9,R4;ADD #32,R4')
    a=part.index('L5606:');z=part.index('L5042:',a)
    segment=part[a:z]
    old='          LDS         R3,FPUL\n          FLOAT       FPUL,FR3\n'
    assert segment.count(old)==1
    part=part[:a]+segment.replace(old,'          LDS         R3,FPUL\nNinjaFinishUV:\n          FLOAT       FPUL,FR3\n',1)+part[z:]
    sub('MOV R14,R5;MOV.W @R5+,R2;FMOV.S FR12,FR4;MOV R12,R4;LDS R2,FPUL;ADD #32,R4;ADD #4,R14;FLOAT FPUL,FR3;FMUL FR4,FR3;FMOV.S FR3,@R4;ADD #4,R4;MOV.W @R5,R3;LDS R3,FPUL;FLOAT FPUL,FR3;FMUL FR4,FR3;FMOV.S FR3,@R4;MOV R12,R4;ADD #32,R4',
        'MOV R14,R4;MOV.W @R4+,R2;FMOV.S FR12,FR4;MOV R12,R5;LDS R2,FPUL;ADD #32,R5;ADD #4,R14;FLOAT FPUL,FR3;FMUL FR4,FR3;FMOV.S FR3,@R5;ADD #4,R5;MOV.W @R4,R3;MOV R12,R4;ADD #32,R4;LDS R3,FPUL;FLOAT FPUL,FR3;FMUL FR4,FR3;FMOV.S FR3,@R5')
    return part


def extend_smooth_texture_strips(text, base):
    """Place the adjoining texture-strip pair and share its local pools."""
    start = text.index("L1241:")
    middle = text.index("L1277:", start)
    end = text.index("L1340:", middle)
    all_strip = fix_tex_all("L1241", text[start:middle])
    cull_strip = fix_tex_cull("L1277", text[middle:end])
    # The second strip's two redundant reserve halfwords are gone.
    # Its consumers in the first strip use the new pool base directly.
    all_strip = re.sub(r"\bL7035\+(2|6|10|14|18|22|26|30|34)\b",
                       lambda m: "L7035" + ("+" + str(int(m[1])-2) if int(m[1]) > 2 else ""),
                       all_strip)
    all_strip = re.sub(r"\bL1241\b", "_us_njmodel_L1241", all_strip)
    cull_strip = re.sub(r"\bL1277\b", "_us_njmodel_L1277", cull_strip)
    cull_strip = re.sub(r"\bL7041\b", "_us_njmodel_L7041", cull_strip)
    body = all_strip + cull_strip
    body = re.sub(r"(?m)^([ \t]*)\.RES\.W[ \t]+1[ \t]*$", r"\1.DATA.W     0", body)
    for name in ("_us_njmodel_L1241", "_us_njmodel_L1277", "_us_njmodel_L7029"):
        base, n = re.subn(r"(?m)^[ \t]*\.IMPORT[ \t]+" + name + r"[ \t]*\n", "", base)
        if n != 1:
            raise ValueError(f"unexpected Ninja texture-strip dispatcher: {name}")
    base = re.sub(r"\b_us_njmodel_L7029\b", "L7029", base)
    start = base.index("          .SECTION    PSTRIP,CODE,ALIGN=4\n")
    end = base.index("          .SECTION", start+1)
    return ("          .EXPORT     _us_njmodel_L1241\n"
            "          .EXPORT     _us_njmodel_L1277\n"
            "          .IMPORT     _us_njmodel_L7041\n" + base[:end] + body + base[end:])


def fix_env_all(label,part):
    assert label=='L1340'
    def line(s):
        op, rest = s.split(' ',1) if ' ' in s else (s,'')
        return '          ' + op.ljust(12) + rest if rest else '          ' + op
    def sub(old,new):
        nonlocal part
        before='\n'.join(map(line,old.split(';')))
        after='\n'.join(map(line,new.split(';'))) if new else ''
        if not new:before+='\n'
        assert part.count(before)==1,old
        part=part.replace(before,after)
    # Swap strip and vertex addresses without changing the callee-save order.
    a=part.index('          STS.L       PR,@-R15')
    z=part.index('          LDS.L       @R15+,PR',a)
    part=part[:a]+re.sub(r'\bR1[34]\b',lambda m:'R13' if m[0]=='R14' else 'R14',part[a:z])+part[z:]
    sub('FMOV.S FR14,@-R15','')
    sub('FMOV.S @R15+,FR14','')
    part=part.replace('L7041:',"          .DATA.L     0\nL7041:",1)
    sub('MOVA L7044+4,R0','')
    sub('ADD R10,R3;MOV.L R3,@R15;ADD #-1,R10;FMOV.S @R0,FR15',
        'ADD R10,R3;ADD #-1,R10;MOV.L R3,@R15')
    sub('FMOV.S FR0,FR14','FMOV.S FR0,FR15')
    sub('FCMP/GT FR3,FR14','FCMP/GT FR3,FR15')
    # The engine turns each normal component into a UV via 0.5*n + 0.5.
    # Native US uses FMAC and loads the scale lazily when emitting the first vertex.
    uv=r'(?m)^L561[24]:[^\n]*\n[ \t]+MOV[ \t]+R14,R5\n(?:(?!^[ \t]+OCBWB)[^\n]*\n)+'
    def project(m):
        prefix=m[0].split(':',1)[0]
        first=prefix=='L5612'
        op=['MOV R14,R5']
        if first:op+=['MOVA NinjaEnvUVHalf,R0']
        op+=['ADD #48,R5']
        if first:op+=['FMOV.S @R0,FR15']
        op+=['FMOV.S @R5+,FR2','MOV R14,R4']
        op+=(['FMOV.S FR15,FR0','ADD #32,R4','FMOV.S FR15,FR3'] if first else
             ['FMOV.S FR15,FR3','ADD #32,R4','FMOV.S FR15,FR0'])
        op+=['FMAC FR0,FR2,FR3','FMOV.S FR15,FR4','FMOV.S FR4,FR0','FMOV.S FR3,@R4','ADD #4,R4',
             'FMOV.S @R5,FR2','FMOV.S FR4,FR3','FMAC FR0,FR2,FR3','FMOV.S FR3,@R4']
        return prefix+':\n'+'\n'.join(map(line,op))+'\n'
    part,n=re.subn(uv,project,part)
    assert n==2
    part,n=re.subn(r"(L7044:[^\n]*\n(?:[^\n]*\n){2})          \.DATA\.L     H'3F000000\n",r'\1',part)
    assert n==1
    part,n=re.subn(r"          \.DATA\.L     H'F0000000\nL6916:", "NinjaEnvUVHalf:\n          .DATA.L     H'3F000000\nL6916:",part)
    assert n==1
    part,n=re.subn(r"          MOV\.L       L7044\+28,R4; H'F0000000\n          MOV\.L       R4,@R14\n",'',part)
    assert n==1
    part=part.replace('L6916:',"L6916:\n          MOV.L       _us_njmodel_env_last_command,R4\n          MOV.L       R4,@R14",1)
    return re.sub(r'\bL7044\+(8|12|16|20|24)\b',lambda m:'L7044+'+str(int(m[1])-4),part)


def fix_env_cull(label,part):
    assert label=='L1369'
    a,z=part.index('          STS.L       PR,@-R15'),part.index('          LDS.L       @R15+,PR')
    part=part[:a]+re.sub(r'\bFR1[23]\b',lambda m:'FR12' if m[0]=='FR13' else 'FR13',part[a:z])+part[z:]
    part,n=re.subn(r"          \.ALIGN +4\n          \.RES\.W +1\nL7046:[^\n]*\n          \.RES\.W +1\n",
                   'NinjaEnvLastCommand:\n          .DATA.L     H\'F0000000\nL7046:\n',part)
    assert n==1
    return re.sub(r'\bL7046\+(2|6|10|14|18|22|26|30)\b',lambda m:'L7046' +
        ('+'+str(int(m[1])-2) if int(m[1])>2 else ''),part)


def extend_smooth_environment_strips(text, base):
    """Share two native environment strip bodies and their actual command pool."""
    start = text.index("L1340:")
    next_strip = text.index("L1369:", start)
    # V0 already contains the compiler's whole cull body; replace it in
    # the same contiguous section so its real halfword entry shares alignment.
    v0 = base.index("          .SECTION    V0,CODE,ALIGN=4\n")
    v0_body = base.index("L1369:", v0)
    end = base.index("          .SECTION", v0_body)
    if base[v0:v0_body] != "          .SECTION    V0,CODE,ALIGN=4\n":
        raise ValueError("unexpected Ninja environment cull prefix")
    env_all = fix_env_all("L1340", text[start:next_strip])
    env_all = re.sub(r"\bL7046\+(2|6|10|14|18|22|26|30)\b", lambda m: "L7046"
                     + ("+" + str(int(m[1])-2) if int(m[1]) > 2 else ""), env_all)
    env_all = re.sub(r"\bL1340\b", "_us_njmodel_L1340", env_all)
    env_all = re.sub(r"\b_us_njmodel_env_last_command\b", "NinjaEnvLastCommand", env_all)
    env_cull = fix_env_cull("L1369", base[v0_body:end])
    env_cull = re.sub(r"\bL1369\b", "_us_njmodel_L1369", env_cull)
    body = env_all + env_cull
    body = re.sub(r"(?m)^([ \t]*)\.RES\.W[ \t]+1[ \t]*$", r"\1.DATA.W     0", body)
    base = base[:v0] + body + base[end:]
    for name in ("_us_njmodel_L1340", "_us_njmodel_L7041"):
        base, n = re.subn(r"(?m)^[ \t]*\.IMPORT[ \t]+" + name + r"[ \t]*\n", "", base)
        if n != 1:
            raise ValueError(f"unexpected Ninja environment-strip dispatcher: {name}")
    return ("          .EXPORT     _us_njmodel_L1340\n"
            "          .EXPORT     _us_njmodel_L1369\n"
            + re.sub(r"\b_us_njmodel_L7041\b", "L7041", base))


def flat_lit_strip_variant(label, text):
    """Apply the native UV/scheduler variants shared with the smooth strips."""
    def rename(text, names):
        return re.sub(r"\b(?:" + "|".join(names) + r")\b", lambda m: names[m[0]], text)
    if label == "L1526":
        names = {"L7061": "L7029", "L7065": "L7033", "L6922": "L6913"}
        text = fix_tex_all("L1241", rename(text, names)).replace("NinjaTexUVScale", "NinjaFlatTexUVScale")
        return rename(text, {b: a for a, b in names.items()})
    if label == "L1562":
        names = {"L7067": "L7035", "L7069": "L7037", "L5667": "L5606", "L5045": "L5042"}
        text = fix_tex_cull("L1277", rename(text, names)).replace("NinjaFinishUV", "NinjaFlatFinishUV")
        return rename(text, {b: a for a, b in names.items()})
    if label == "L1465":
        setup = "          MOV.L       L7057+10,R9; __njm_col2\n          MOV         R4,R13\n"
        loader = "          MOV.L       L7057+14,R2; L873\n          MOV         #0,R3\n"
        if text.count(setup + loader) != 1:
            raise ValueError("unexpected Ninja flat strip scheduler")
        return text.replace(setup + loader, loader + setup)
    if label != "L1432":
        raise ValueError("unexpected Ninja flat strip variant")
    return text


def extend_flat_lit_strips(text, base):
    """Keep four flat-lit strips and the pools shared by each adjacent pair."""
    labels = ("L1432", "L1465", "L1526", "L1562", "L1625")
    parts = []
    for name, next_name in zip(labels, labels[1:]):
        start = text.index(name + ":")
        end = text.index(next_name + ":", start)
        body = flat_lit_strip_variant(name, text[start:end])
        if name == "L1526":
            # The native texture cull pool drops both compiler pad halfwords.
            body = re.sub(r"\bL7067\+(2|6|10|14|18|22|26|30|34)\b", lambda m: "L7067" +
                          ("+" + str(int(m[1])-2) if int(m[1]) > 2 else ""), body)
        parts.append(body)
    body = "".join(parts)
    body = re.sub(r"(?m)^([ \t]*)\.RES\.W[ \t]+1[ \t]*$", r"\1.DATA.W     0", body)
    names = labels[:-1] + ("L7052", "L7061")
    for name in names + ("L7073",):
        body = re.sub(r"\b" + name + r"\b", "_us_njmodel_" + name, body)
    v2 = base.index("          .SECTION    V2,CODE,ALIGN=4\n")
    v2_end = base.index("          .SECTION", v2+1)
    base = base[:v2] + base[v2_end:]
    strip = base.index("          .SECTION    PSTRIP,CODE,ALIGN=4\n")
    strip_end = base.index("          .SECTION", strip+1)
    base = base[:strip_end] + body + base[strip_end:]
    for name in names:
        base, n = re.subn(r"(?m)^[ \t]*\.IMPORT[ \t]+_us_njmodel_" + name + r"[ \t]*\n", "", base)
        if n != 1:
            raise ValueError(f"unexpected Ninja flat strip entry/pool: {name}")
    return ("".join("          .EXPORT     _us_njmodel_" + n + "\n" for n in names)
            + "          .IMPORT     _us_njmodel_L7073\n" + base)


def unlit_strip_variant(label, part):
    def line(s):
        op, rest = s.split(' ',1) if ' ' in s else (s,'')
        return '          ' + op.ljust(12) + rest if rest else '          ' + op
    def sub(old,new,count=1):
        nonlocal part
        before='\n'.join(map(line,old.split(';')))
        after='\n'.join(map(line,new.split(';'))) if new else ''
        if not new:before+='\n'
        if part.count(before)!=count: raise ValueError(f"{label}: unexpected {old}")
        part=part.replace(before,after)
    def fragment(start,end,changes):
        nonlocal part
        a=part.index(start+':');z=part.index(end+':',a) if end else len(part)
        p=part[a:z]
        for old,new in changes:
            if p.count(old)!=1:raise ValueError(f"{label}: unexpected {old}")
            p=p.replace(old,new)
        part=part[:a]+p+part[z:]
    if label=='L1625':
        a=part.index('          STS.L       PR,@-R15')
        z=part.index('          LDS.L       @R15+,PR',a)
        ren={'R14':'R12','R12':'R14','R13':'R10','R10':'R11','R11':'R13'}
        part=part[:a]+re.sub(r'\bR1[0-4]\b',lambda m:ren[m[0]],part[a:z])+part[z:]
        sub('MOV.L @(4,R12),R14;MOV.L @(20,R12),R13','MOV.L @(20,R12),R13;MOV.L @(4,R12),R14')
        sub('MOVA L7076+2,R0;FMOV.S @R0,FR15','')
        uv=r'(?m)^          MOV +R13,R4\n          MOV\.L +@R15\+,R3\n(?:(?!^L762[36]:)[^\n]*\n)+'
        def project(m):
            common=['MOV R13,R5','MOV.L @R15+,R3']
            first=m.end()==part.index('L7623:')
            if not first:common+=['FMOV.S FR15,FR4']
            common+=['MOV R12,R4']+(['ADD #32,R4','MOV.L R0,@R3','MOVA NinjaUnlitUVScale,R0'] if first else
                ['MOV.L R0,@R3','ADD #32,R4'])
            common+=['MOV.W @R5+,R2','ADD #4,R13']
            if first:common+=['FMOV.S @R0,FR15']
            common+=['LDS R2,FPUL']
            if first:common+=['FMOV.S FR15,FR4']
            common+=['FLOAT FPUL,FR3','FMUL FR4,FR3','FMOV.S FR3,@R4','ADD #4,R4','MOV.W @R5,R3',
                     'LDS R3,FPUL','FLOAT FPUL,FR3','FMUL FR4,FR3','FMOV.S FR3,@R4','MOV R12,R4','ADD #32,R4']
            return '\n'.join(map(line,common))+'\n'
        part,n=re.subn(uv,project,part)
        assert n==2
        sub(".DATA.L H'3B800000",'')
        sub(".DATA.L H'00000014+__nj_light_material_;.DATA.L L992;.DATA.L H'F0000000",".DATA.L H'00000014+__nj_light_material_;.DATA.L L992;NinjaUnlitUVScale:;.DATA.L H'3B800000;.DATA.L H'F0000000")
        part=part.replace('          NinjaUnlitUVScale:', 'NinjaUnlitUVScale:')
        return re.sub(r'\bL7076\+(6|10|14|18|22)\b',lambda m:'L7076+'+str(int(m[1])-4),part)
    assert label=='L1650'
    fragment('L5677','L7080',[
        ('@(R0,R9),FR5','@(R0,R9),TMP'),
        ('@(R0,R9),FR4','@(R0,R9),FR5'),('TMP','FR4'),('FR5,FR3','FR4,FR3'),('FR4,FR2','FR5,FR2')])
    fragment('L5683','L7083',[('FR13,FR5','FR13,FR4'),('FR14,FR4','FR14,FR5')])
    fragment('L5681','L7628',[
       ('MOV         R14,R4','MOV         R14,R5'),('MOV         R10,R5','MOV         R10,R4'),
       ('ADD         #32,R5','ADD         #32,R4'),('MOV.W       @R4+,R2','MOV.W       @R5+,R2'),
       ('ADD         #4,R5','ADD         #4,R4'),('MOV.W       @R4,R3','MOV.W       @R5,R3')])
    a=part.index('L5681:');z=part.index('L7628:',a)
    p=part[a:z]
    assert p.count('FMOV.S      FR3,@R5')==2
    return part[:a]+p.replace('FMOV.S      FR3,@R5','FMOV.S      FR3,@R4')+part[z:]


def extend_unlit_strips(text, base):
    """Place the unlit UV strip pair at the contiguous native entries."""
    start = text.index("L1625:")
    middle = text.index("L1650:", start)
    end = text.index("L1702:", middle)
    body = (unlit_strip_variant("L1625", text[start:middle])
            + unlit_strip_variant("L1650", text[middle:end]))
    body = re.sub(r"(?m)^([ \t]*)\.RES\.W[ \t]+1[ \t]*$", r"\1.DATA.W     0", body)
    names = ("L1625", "L1650")
    for name in names + ("L7081",):
        body = re.sub(r"\b" + name + r"\b", "_us_njmodel_" + name, body)
    v3 = base.index("          .SECTION    V3,CODE,ALIGN=4\n")
    v3_end = base.index("          .SECTION", v3+1)
    base = base[:v3] + base[v3_end:]
    strip = base.index("          .SECTION    PSTRIP,CODE,ALIGN=4\n")
    strip_end = base.index("          .SECTION", strip+1)
    base = base[:strip_end] + body + base[strip_end:]
    for name in names + ("L7073",):
        base, n = re.subn(r"(?m)^[ \t]*\.IMPORT[ \t]+_us_njmodel_" + name + r"[ \t]*\n", "", base)
        if n != 1:
            raise ValueError(f"unexpected Ninja unlit strip entry/pool: {name}")
    base = re.sub(r"\b_us_njmodel_L7073\b", "L7073", base)
    return ("".join("          .EXPORT     _us_njmodel_" + n + "\n" for n in names)
            + base)


def flat_unlit_env_variant(label, part):
    """Restore the original environment projection and culling register ordering."""
    def line(s):
        op, rest = s.split(' ',1) if ' ' in s else (s,'')
        return '          ' + op.ljust(12) + rest if rest else '          ' + op
    def sub(old,new,count=1):
        nonlocal part
        before='\n'.join(map(line,old.split(';')))
        after='\n'.join(map(line,new.split(';'))) if new else ''
        if not new:before+='\n'
        if part.count(before)!=count: raise ValueError(f"{label}: unexpected {old}")
        part=part.replace(before,after)
    def regs(ren):
        nonlocal part
        a=part.index('          STS.L       PR,@-R15')
        z=part.index('          LDS.L       @R15+,PR',a)
        part=part[:a]+re.sub(r'\b(?:'+'|'.join(ren)+r')\b',lambda m:ren[m[0]],part[a:z])+part[z:]
    if label=='L1702':
        regs({'R12':'R13','R13':'R12'})
        sub('FMOV.S FR14,@-R15','')
        sub('FMOV.S @R15+,FR14','')
        part=part.replace('L7081:',"          .DATA.L     0\nL7081:",1)
        sub('MOVA L7085+2,R0;FMOV.S @R0,FR15','')
        sub('FMOV.S FR0,FR14','FMOV.S FR0,FR15')
        sub('FCMP/GT FR3,FR14','FCMP/GT FR3,FR15')
        uv=r'(?m)^L5689:[^\n]*\n[ \t]+MOV[ \t]+R14,R5\n(?:(?!^[ \t]+OCBWB)[^\n]*\n)+|^L5691:[^\n]*\n[ \t]+MOV[ \t]+R14,R5\n(?:(?!^[ \t]+OCBWB)[^\n]*\n)+'
        def project(m):
            prefix=m[0].split(':',1)[0]
            first=prefix=='L5689'
            op=['MOV R14,R5']
            if first:op+=['MOVA NinjaFlatEnvHalf,R0']
            op+=['ADD #48,R5']
            if first:op+=['FMOV.S @R0,FR15']
            op+=['FMOV.S @R5+,FR2','MOV R14,R4']
            op+=(['FMOV.S FR15,FR0','ADD #32,R4','FMOV.S FR15,FR3'] if first else
                 ['FMOV.S FR15,FR3','ADD #32,R4','FMOV.S FR15,FR0'])
            op+=['FMAC FR0,FR2,FR3','FMOV.S FR15,FR4','FMOV.S FR4,FR0','FMOV.S FR3,@R4','ADD #4,R4',
                 'FMOV.S @R5,FR2','FMOV.S FR4,FR3','FMAC FR0,FR2,FR3','FMOV.S FR3,@R4']
            return prefix+':\n'+'\n'.join(map(line,op))+'\n'
        part,n=re.subn(uv,project,part)
        assert n==2
        sub('MOV.L R4,@R14;MOV R14,R4;BRA L6927','MOV.L R4,@R14;BRA L6927')
        part=part.replace('L6927:','L6927:\n          MOV         R14,R4',1).replace(
            'MOV         R14,R4                            ','MOV         R14,R4')
        part,n=re.subn(r"          \.RES\.W +1\nL7085:[^\n]*\n          \.DATA\.W     H'7FFF\n          \.DATA\.L     H'3F000000\n",
                       "L7085:\n          .DATA.W     H'7FFF\n          .DATA.W     0\n",part)
        assert n==1
        part,n=re.subn(r"          \.DATA\.L     L992\n          \.DATA\.L     H'F0000000\nL6927:",
                       "          .DATA.L     L992\nNinjaFlatEnvHalf:\n          .DATA.L     H'3F000000\n          .DATA.L     H'F0000000\nL6927:",part)
        assert n==1
        return re.sub(r'\bL7085\+(6|10|14|18|22|26)\b',lambda m:'L7085+'+str(int(m[1])+(2 if int(m[1])==26 else -2)),part)
    if label=='L1733':
        regs({'FR12':'FR14','FR14':'FR12'})
        part,n=re.subn(r"          \.ALIGN +4\n          \.RES\.W +1\nL7087:[^\n]*\n          \.RES\.W +1\n",
                       "\nL7087:\n",part)
        assert n==1
        return re.sub(r'\bL7087\+(2|6|10|14|18|22|26|30)\b',lambda m:'L7087'+
                      ('+'+str(int(m[1])-2) if int(m[1])>2 else ''),part)
    if label=='L1799':
        sub('MOVA L7096+22,R0;FMOV.S @R0,FR15;ADD #32,R4;FMOV.S @R5+,FR2;FMOV.S FR15,FR3;FMOV.S FR15,FR0',
            'MOVA L7096+22,R0;FMOV.S @R0,FR15;ADD #32,R4;FMOV.S @R5+,FR2;FMOV.S FR15,FR0;FMOV.S FR15,FR3')
        return part
    assert label=='L1820'
    regs({'FR12':'FR13','FR13':'FR14','FR14':'FR12'})
    return part


def extend_flat_unlit_env_strips(text, base):
    """Keep flat-lit and unlit environment strips with their native shared pools."""
    labels = ("L1702", "L1733", "L1799", "L1820", "L1876")
    parts = []
    for name, next_name in zip(labels, labels[1:]):
        start = text.index(name + ":")
        end = text.index(next_name + ":", start)
        body = flat_unlit_env_variant(name, text[start:end])
        if name == "L1702":
            # The next strip places the first pool word at its label, not +2.
            body = re.sub(r"\bL7087\+(2|6|10|14|18|22|26|30)\b", lambda m: "L7087" +
                          ("+" + str(int(m[1])-2) if int(m[1]) > 2 else ""), body)
        parts.append(body)
    body = "".join(parts)
    body = re.sub(r"(?m)^([ \t]*)\.RES\.W[ \t]+1[ \t]*$", r"\1.DATA.W     0", body)
    names = labels[:-1] + ("L7081", "L7093")
    for name in names + ("L7102",):
        body = re.sub(r"\b" + name + r"\b", "_us_njmodel_" + name, body)
    for old in ("V4", "V5", "V6"):
        lo = base.index(f"          .SECTION    {old},CODE,ALIGN=4\n")
        hi = base.index("          .SECTION", lo+1)
        base = base[:lo] + base[hi:]
    strip = base.index("          .SECTION    PSTRIP,CODE,ALIGN=4\n")
    strip_end = base.index("          .SECTION", strip+1)
    base = base[:strip_end] + body + base[strip_end:]
    for name in names:
        base, n = re.subn(r"(?m)^[ \t]*\.IMPORT[ \t]+_us_njmodel_" + name + r"[ \t]*\n", "", base)
        if n != 1:
            raise ValueError(f"unexpected Ninja environment strip entry/pool: {name}")
    return ("".join("          .EXPORT     _us_njmodel_" + n + "\n" for n in names)
            + base)


def unlit_plain_variant(label, part):
    """Retain native color packet write order and culling coordinates."""
    def line(s):
        op, rest = s.split(' ',1) if ' ' in s else (s,'')
        return '          ' + op.ljust(12) + rest if rest else '          ' + op
    def sub(old,new,count=1):
        nonlocal part
        before='\n'.join(map(line,old.split(';')))
        after='\n'.join(map(line,new.split(';'))) if new else ''
        if not new:before+='\n'
        if part.count(before)!=count: raise ValueError(f"{label}: unexpected {old}")
        part=part.replace(before,after)
    if label=='L1876':
        # Keep the strip-count live in R9 instead of spilling it around the loop.
        a=part.index('          MOV.L       @R15,R3\n')
        z=part.index('          BRA         L6931',a)
        part=part[:a]+'\n'.join(map(line,['MOV.L @R15,R9','MOV #0,R10',
            'MOV.L L7102+26,R3; __nj_vertex_buf_','MOV.L @R15,R13','MOV.W @(2,R9),R0',
            'MOV.L @R3,R12','MOV.L @(4,R13),R13','EXTU.W R0,R9']))+'\n'+part[z:]
        part,n=re.subn(r"          \.ALIGN +4\n          \.RES\.W +1\nL7102:[^\n]*\n          \.RES\.W +1\n",
                       "L7102:\n",part)
        assert n==1
        part=re.sub(r'\bL7102\+(2|6|10|14|18|22|26)\b',lambda m:'L7102'+
                    ('+'+str(int(m[1])-2) if int(m[1])>2 else ''),part)
        part,n=re.subn(r"          MOV\.L       L7105\+2,R9 ; H'\E0000000\n".replace(r'\E','E'),"",part)
        assert n==1
        sub("MOV.L R9,@R14;MOV R9,R4","MOV.L L7105+2,R4;MOV.L R4,@R14")
        # Move pointer increments ahead of independent material component fetches.
        def schedule(m):
            return m[0].split(':',1)[0]+':\n        ADD         #32,R4\n'+m[0].split('\n',1)[1].replace(
                "        ADD         #32,R4\n","",1).replace(
                "        FMOV.S      @R5+,FR3\n        ADD         #4,R4\n","        ADD         #4,R4\n        FMOV.S      @R5+,FR3\n",1)
        color=r'(?m)^L766[25]:[^\n]*\n(?:(?!^[ \t]+OCBWB)[^\n]*\n)+'
        part,n=re.subn(color,schedule,part)
        assert n==2
        sub('MOV.L @R15,R3;ADD #-1,R3;TST R3,R3;BT/S L7106;MOV.L R3,@R15',
            'DT R9;BT L7106')
        a=part.index('L7106:');z=part.index('          ADD         #4,R15',a)
        p=part[a:z]
        p=re.sub(r'\bR[23]\b',lambda m:'R2' if m[0]=='R3' else 'R3',p)
        part=part[:a]+p+part[z:]
        return re.sub(r'\bL7105\+(2|6|10|14|18|22|26)\b',lambda m:'L7105+'+str(int(m[1])+2),part)
    assert label=='L1895'
    part,n=re.subn(r"          \.RES\.W +1\nL7105:[^\n]*\n          \.DATA\.W     H'7FFF\n",
                   "L7105:\n          .DATA.W     H'7FFF\n          .DATA.W     0\n",part)
    assert n==1
    part=re.sub(r'\bL7105\+(2|6|10|14|18|22|26)\b',lambda m:'L7105+'+str(int(m[1])+2),part)
    for name,next_name in (('L5726','L5728'),('L5731','L7109')):
        a=part.index(name+':');z=part.index(next_name+':',a)
        p=part[a:z]
        if name=='L5726':
            end=p.index('          FMOV.S      FR3,FR4')
            p=re.sub(r'\bFR(13|14|4|5)\b',lambda m:{'13':'FR14','14':'FR13','4':'FR5','5':'FR4'}[m[1]],p[:end])+p[end:]
        else:
            p=re.sub(r'\bFR(13|14|4|5)\b',lambda m:{'13':'FR14','14':'FR13','4':'FR5','5':'FR4'}[m[1]],p)
        part=part[:a]+p+part[z:]
    for advance in (32,4):
        operand = f"        ADD         #{advance},R4\n"
        fetch = "        FMOV.S      @R5+,FR3\n"
        if part.count(fetch+operand)!=5:
            raise ValueError("unexpected Ninja unlit strip material scheduler")
        part=part.replace(fetch+operand,operand+fetch)
    return part


def extend_plain_unlit_strips(text, base):
    """Add unlit plain strips and keep the next unit aligned at its literal pool."""
    labels = ("L1876", "L1895", "L1934")
    parts = []
    for name, next_name in zip(labels, labels[1:]):
        start = text.index(name + ":")
        end = text.index(next_name + ":", start)
        parts.append(unlit_plain_variant(name, text[start:end]))
    body = "".join(parts)
    body = re.sub(r"(?m)^([ \t]*)\.RES\.W[ \t]+1[ \t]*$", r"\1.DATA.W     0", body)
    # V8 already reserves its initial halfword for this transfer. Move the
    # actual return delay-slot instruction there so both own ranges stay intact.
    delay = "          MOV.L       @R15+,R14\n"
    if not body.endswith("          RTS\n" + delay):
        raise ValueError("unexpected Ninja unlit cull return")
    body = body[:-len(delay)]
    old = "          .SECTION    V8,CODE,ALIGN=4\n          .RES.W      1\nL1934:"
    new = "          .SECTION    V8,CODE,ALIGN=4\n" + delay + "L1934:"
    if base.count(old) != 1:
        raise ValueError("unexpected Ninja next strip prefix")
    base = base.replace(old,new)
    for name in labels[:-1]:
        body = re.sub(r"\b" + name + r"\b", "_us_njmodel_" + name, body)
    # References in the previous strip used a placeholder for a pool whose
    # discarded pad halfword preceded the first real word by two bytes.
    base,n=re.subn(r"\b_us_njmodel_L7102\+(2|6|10|14|18|22|26)\b",
                   lambda m:"L7102" + ("+"+str(int(m[1])-2) if int(m[1])>2 else ""),base)
    if not n:
        raise ValueError("missing predecessor Ninja unlit pool references")
    strip = base.index("          .SECTION    PSTRIP,CODE,ALIGN=4\n")
    strip_end = base.index("          .SECTION", strip+1)
    base = base[:strip_end] + body + base[strip_end:]
    for name in labels[:-1]+("L7102",):
        base,n=re.subn(r"(?m)^[ \t]*\.IMPORT[ \t]+_us_njmodel_" + name + r"[ \t]*\n","",base)
        if n != 1:
            raise ValueError(f"unexpected Ninja plain strip entry/pool: {name}")
    return ("".join("          .EXPORT     _us_njmodel_" + n + "\n" for n in labels[:-1]) + base)


def near_checked_variants(label,part):
    """Preserve native near-plane tests, rolling strip coordinates and UV scheduling."""
    def line(s):
        op, rest = s.split(' ',1) if ' ' in s else (s,'')
        return '          ' + op.ljust(12) + rest if rest else '          ' + op
    def sub(old,new,count=1):
        nonlocal part
        before='\n'.join(map(line,old.split(';')))
        after='\n'.join(map(line,new.split(';')))
        if part.count(before)!=count: raise ValueError(f"{label}: unexpected {old} ({part.count(before)})")
        part=part.replace(before,after)
    def swap(start,end,one,two):
        nonlocal part
        a=part.index(start);z=part.index(end,a)
        p=re.sub(r'\b(?:'+one+'|'+two+r')\b',lambda m:two if m[0]==one else one,part[a:z])
        part=part[:a]+p+part[z:]
    if label=='L1934':
        start=line('FMOV.S @(R0,R11),FR7')
        end=line('FMOV.S FR8,FR1')
        swap(start,end,'FR7','FR8')
        return part
    mask={'L2006':'L7119','L2078':'L7126','L2161':'L7134'}
    m=mask[label]
    exp=r'(?m)^([ \t]+MOV\.L[ \t]+'+m+r'\+4),R2([^\n]*\n[ \t]+EXTU\.W[ \t]+R3,R3\n[ \t]+TST[ \t]+)R2,R3'
    part,n=re.subn(exp,r'\1,R4\2R4,R3',part)
    if n!=1:raise ValueError(f"{label}: unexpected strip winding mask")
    if label=='L2006':return part
    if label=='L2078':
        x=line('FMOV.S @(R0,R12),FR13')
        z=line('FSUB FR2,FR3')
        swap(x,z,'FR13','FR14')
        sub('FMOV.S FR13,FR5;MOV #4,R0;MOV.L @(12,R15),R3;MOV R12,R11;FMOV.S @(R0,R10),FR13;MOV #8,R0;FMOV.S FR14,FR4;ADD #-1,R3;FMOV.S @(R0,R10),FR14',
            'FMOV.S FR14,FR5;MOV #4,R0;MOV.L @(12,R15),R3;MOV R12,R11;FMOV.S @(R0,R10),FR14;MOV #8,R0;FMOV.S FR13,FR4;ADD #-1,R3;FMOV.S @(R0,R10),FR13')
        return part
    x=line('FMOV.S @(R0,R11),FR14')
    z=line('FSUB FR2,FR3')
    swap(x,z,'FR13','FR14')
    sub('FMOV.S FR14,FR6;MOV #4,R0;MOV.L @(8,R15),R3;MOV R11,R9;FMOV.S @(R0,R12),FR14;MOV #8,R0;FMOV.S FR13,FR5;ADD #-1,R3;FMOV.S @(R0,R12),FR13',
        'FMOV.S FR13,FR6;MOV #4,R0;MOV.L @(8,R15),R3;MOV R11,R9;FMOV.S @(R0,R12),FR13;MOV #8,R0;FMOV.S FR14,FR5;ADD #-1,R3;FMOV.S @(R0,R12),FR14')
    for tag,vertex,before,cache in (
        ('L5814','R11','R4','none'),('L5819','R9','R4','early'),
        ('L5820','R11','R5','none'),('L5823','R12','R5','late')):
        a=part.index(tag+':');z=part.index('          LDS         R3,FPUL',a)
        ed=part.index('          FMOV.S      FR3,@R',z)+len('          FMOV.S      FR3,@R5')
        old=part[a:ed]
        after='R5' if before=='R4' else 'R4'
        p=old
        cache_ops=[f'MOV {vertex},R4','ADD #32,R4']
        if cache=='early':
            seq='\n'.join(map(line,cache_ops))+'\n'
            # Preserve only the pointer reload after emitting both UV floats.
            pos=p.index(line('MOV.W @R4,R3'))
            assert p[pos:].count(seq)==1
            p=p[:pos]+p[pos:].replace(seq,'',1)
        p=re.sub(r'\b(R4|R5)\b',lambda m:after if m[0]==before else before,p)
        # Avoid changing FR4 and retain the chosen RX as the store address.
        if not p.endswith('@'+before):p=p[:-2]+before
        if cache=='early':p+='\n'+'\n'.join(map(line,cache_ops))
        tail = part[ed:]
        if cache=='late':
            reload = '\n' + '\n'.join(map(line,cache_ops))
            if not tail.startswith(reload):
                raise ValueError(f"{label}: missing late vertex cache pointer reload")
            tail = tail[len(reload):]
            anchor = '\n'+line('LDS R3,FPUL')
            assert p.count(anchor)==1
            p = p.replace(anchor, reload+anchor)
        part=part[:a]+p+tail
    return part


def extend_near_checked_strips(text, base):
    """Keep the native near/checked strip pair for each material mode."""
    labels = ("L1934", "L2006", "L2078", "L2161", "L2237")
    parts = []
    for name, next_name in zip(labels, labels[1:]):
        start = text.index(name + ":")
        end = text.index(next_name + ":", start)
        parts.append(near_checked_variants(name, text[start:end]))
    body = "".join(parts)
    body = re.sub(r"(?m)^([ \t]*)\.RES\.W[ \t]+1[ \t]*$", r"\1.DATA.W     0", body)
    delay = "          MOV.L       @R15+,R14\n"
    if not body.endswith("          RTS\n" + delay):
        raise ValueError("unexpected Ninja smooth texture check return")
    body = body[:-len(delay)]
    # Reuse the preceding strip's real delay slot from V8, and move the
    # last slot from this group into the following VC unit's alignment pad.
    first = "          .SECTION    V8,CODE,ALIGN=4\n" + delay + "L1934:"
    pad = "          .SECTION    VC,CODE,ALIGN=4\n          .RES.W      1\nL2237:"
    if base.count(first)!=1 or base.count(pad)!=1:
        raise ValueError("unexpected Ninja boundary prefixes")
    base = base.replace(pad, "          .SECTION    VC,CODE,ALIGN=4\n" + delay + "L2237:")
    names = labels[:-1] + ("L7116", "L7131")
    for name in names + ("L998",):
        body = re.sub(r"\b"+name+r"\b", "_us_njmodel_"+name, body)
    for old in ("V8", "VA"):
        lo = base.index(f"          .SECTION    {old},CODE,ALIGN=4\n")
        hi = base.index("          .SECTION", lo+1)
        base = base[:lo] + base[hi:]
    strip = base.index("          .SECTION    PSTRIP,CODE,ALIGN=4\n")
    strip_end = base.index("          .SECTION", strip+1)
    base = base[:strip_end] + delay + body + base[strip_end:]
    for name in names:
        base, n = re.subn(r"(?m)^[ \t]*\.IMPORT[ \t]+_us_njmodel_" + name + r"[ \t]*\n", "", base)
        if n != (0 if name in ("L2078", "L2161") else 1):
            raise ValueError(f"unexpected Ninja near/checked strip entry/pool: {name}")
    return ("".join("          .EXPORT     _us_njmodel_" + n + "\n" for n in names) + base)


def near_flat_variants(label,part):
    """Follow the native winding-mask and rolling-coordinate registers."""
    if label in ('L2237','L2312','L2457'):
        pool={'L2237':'L7141','L2312':'L7149','L2457':'L7164'}[label]
        exp=r'(?m)^([ \t]+MOV\.L[ \t]+'+pool+r'\+4),R2([^\n]*\n[ \t]+EXTU\.W[ \t]+R3,R3\n[ \t]+TST[ \t]+)R2,R3'
        part,n=re.subn(exp,r'\1,R4\2R4,R3',part)
        if n!=1:raise ValueError(f"{label}: unexpected strip winding mask")
        return part
    if label=='L2529':
        normalized=re.sub(r'\bL7171\b','L7126',part)
        return re.sub(r'\bL7126\b','L7171',near_checked_variants('L2078',normalized))
    assert label=='L2383'
    def line(s):
        op, rest = s.split(' ',1) if ' ' in s else (s,'')
        return '          ' + op.ljust(12) + rest if rest else '          ' + op
    def sub(old,new):
        nonlocal part
        before='\n'.join(map(line,old.split(';')))
        after='\n'.join(map(line,new.split(';')))
        if part.count(before)!=1:raise ValueError(f"{label}: unexpected {old} ({part.count(before)})")
        part=part.replace(before,after)
    sub('FMOV.S @(R0,R12),FR13;FMOV.S @(R0,R11),FR5;MOV #8,R0;FMOV.S @(R0,R12),FR14;FMOV.S @(R0,R11),FR6',
        'FMOV.S @(R0,R12),FR14;FMOV.S @(R0,R11),FR6;MOV #8,R0;FMOV.S @(R0,R12),FR13;FMOV.S @(R0,R11),FR5')
    x=part.index('L5872:')
    a=part.index(line('FMOV.S FR13,FR3'),x);z=part.index(line('FSUB FR2,FR3'),a)
    ren={'FR13':'FR14','FR14':'FR13','FR5':'FR6','FR6':'FR5'}
    part=part[:a]+re.sub(r'\b(FR13|FR14|FR5|FR6)\b',lambda m:ren[m[1]],part[a:z])+part[z:]
    sub('FMOV.S FR13,FR5;MOV #4,R0;MOV.L @(8,R15),R3;MOV R12,R11;FMOV.S @(R0,R13),FR13;MOV #8,R0;FMOV.S FR14,FR6;ADD #-1,R3;FMOV.S @(R0,R13),FR14',
        'FMOV.S FR14,FR6;MOV #4,R0;MOV.L @(8,R15),R3;MOV R12,R11;FMOV.S @(R0,R13),FR14;MOV #8,R0;FMOV.S FR13,FR5;ADD #-1,R3;FMOV.S @(R0,R13),FR13')
    return part


def extend_flat_near_strips(text, base):
    """Place the native environment and flat near-plane strips with shared pools."""
    labels = ("L2237","L2312","L2383","L2457","L2529","L2612")
    parts = []
    for name, next_name in zip(labels, labels[1:]):
        start = text.index(name + ":")
        end = text.index(next_name + ":", start)
        parts.append(near_flat_variants(name, text[start:end]))
    body = "".join(parts)
    body = re.sub(r"(?m)^([ \t]*)\.RES\.W[ \t]+1[ \t]*$", r"\1.DATA.W     0", body)
    delay = "          MOV.L       @R15+,R14\n"
    if not body.endswith("          RTS\n"+delay):
        raise ValueError("unexpected Ninja flat texture near return")
    body = body[:-len(delay)]
    first = "          .SECTION    VC,CODE,ALIGN=4\n"+delay+"L2237:"
    pad = "          .SECTION    V11,CODE,ALIGN=4\n          .RES.W      1\nL2612:"
    if base.count(first)!=1 or base.count(pad)!=1:
        raise ValueError("unexpected Ninja flat near strip prefixes")
    base = base.replace(pad, "          .SECTION    V11,CODE,ALIGN=4\n"+delay+"L2612:")
    names = labels[:-1]+("L7145","L7153","L7167")
    for name in names+("L1026",):
        body = re.sub(r"\b"+name+r"\b","_us_njmodel_"+name,body)
    for old in ("VC","VD","VF"):
        lo=base.index(f"          .SECTION    {old},CODE,ALIGN=4\n")
        hi=base.index("          .SECTION",lo+1)
        base=base[:lo]+base[hi:]
    strip=base.index("          .SECTION    PSTRIP,CODE,ALIGN=4\n")
    strip_end=base.index("          .SECTION",strip+1)
    base=base[:strip_end]+delay+body+base[strip_end:]
    for name in names:
        base,n=re.subn(r"(?m)^[ \t]*\.IMPORT[ \t]+_us_njmodel_"+name+r"[ \t]*\n","",base)
        if n != (0 if name in ("L2237","L2312","L2529") else 1):
            raise ValueError(f"unexpected Ninja flat near strip entry/pool: {name}")
    return "".join("          .EXPORT     _us_njmodel_"+n+"\n" for n in names)+base


def unlit_near_variants(label,part):
    """Retain the native winding mask, strip coordinate registers and UV writes."""
    def line(s):
        op, rest = s.split(' ',1) if ' ' in s else (s,'')
        return '          ' + op.ljust(12) + rest if rest else '          ' + op
    def sub(old,new,count=1):
        nonlocal part
        before='\n'.join(map(line,old.split(';')))
        after='\n'.join(map(line,new.split(';')))
        if part.count(before)!=count:raise ValueError(f"{label}: unexpected {old}: {part.count(before)}")
        part=part.replace(before,after)
    def rename(text,d):
        return re.sub(r'\b(?:'+'|'.join(d)+r')\b',lambda m:d[m[0]],text)
    def region(a,z,edit):
        nonlocal part
        lo=part.index(a);hi=part.index(z,lo) if z else len(part)
        part=part[:lo]+edit(part[lo:hi])+part[hi:]
    if label=='L2612':
        aliases={'L7179':'L7134','L5947':'L5814','L5952':'L5819','L5953':'L5820','L5956':'L5823'}
        return rename(near_checked_variants('L2161',rename(part,aliases)),{b:a for a,b in aliases.items()})
    pool={'L2691':'L7186','L2751':'L7190','L2809':'L7196','L2884':'L7204'}[label]
    plus='2' if label=='L2751' else '4'
    exp=r'(?m)^([ \t]+MOV\.L[ \t]+'+pool+r'\+'+plus+r'),R2([^\n]*\n[ \t]+EXTU\.W[ \t]+R3,R3\n[ \t]+TST[ \t]+)R2,R3'
    part,n=re.subn(exp,r'\1,R4\2R4,R3',part)
    if n!=1:raise ValueError(f"{label}: unexpected strip winding mask")
    if label in ('L2809','L2884'):return part
    if label=='L2691':
        region('L5960:',line('ADD #28,R15'),lambda p:rename(p,{'R10':'R11','R11':'R10'}))
        sub('FMOV.S @(R0,R11),FR6;FMOV.S @(R0,R12),FR13;MOV #8,R0;FMOV.S @(R0,R11),FR5;MOV R11,R5;FMOV.S @(R0,R12),FR14',
            'FMOV.S @(R0,R11),FR4;FMOV.S @(R0,R12),FR14;MOV #8,R0;FMOV.S @(R0,R11),FR5;MOV R11,R5;FMOV.S @(R0,R12),FR13')
        region(line('MOVA L7186+8,R0'),'L5961:',lambda p:rename(p,{'FR4':'FR6'}))
        sub('FMOV.S FR12,FR4','FMOV.S FR12,FR6',2)
        sub('FMOV.S FR0,FR4;FMUL FR15,FR4;FLDI0 FR3;FCMP/GT FR3,FR4',
            'FMOV.S FR0,FR6;FMUL FR15,FR6;FLDI0 FR3;FCMP/GT FR3,FR6')
        region('L5963:',line('FSUB FR2,FR3'),
               lambda p:rename(p,{'FR13':'FR14','FR14':'FR13','FR6':'FR4'}))
        sub('FMOV.S FR3,FR4;FMUL FR15,FR4;FLDI0 FR3;FCMP/GT FR3,FR4',
            'FMOV.S FR3,FR6;FMUL FR15,FR6;FLDI0 FR3;FCMP/GT FR3,FR6')
        sub('FLDI1 FR4;FNEG FR4','FLDI1 FR6;FNEG FR6')
        sub('FCMP/GT FR4,FR3','FCMP/GT FR6,FR3',2)
        region('L5973:','L7188:',lambda p:rename(p,{'FR13':'FR14','FR14':'FR13','FR6':'FR4'}))
        return part
    assert label=='L2751'
    a=part.index(line('BT/S L5975')); z=part.index(line('BRA L6954'),a)
    setup=[
     'BT L5975',"MOV.L L7187+52,R2 ; H'00008000",'BRA L5976','NOP',
     'L5975:','MOV #0,R2','L5976:','MOV.L R2,@(20,R15)','MOV #0,R1',
     'MOV.L L7187+56,R2; __nj_vertex_buf_','MOV.W @(2,R12),R0','MOV.L @(4,R12),R13',
     'MOV.L @(20,R12),R14','EXTU.W R0,R0','MOV.L R0,@(16,R15)','MOV.L @R2,R3',
     'MOV.L R3,@(4,R15)','MOV.L R1,@(8,R15)']
    part=part[:a]+'\n'.join(s if s.endswith(':') else line(s) for s in setup)+'\n'+part[z:]
    part=part.replace('L7187:',"          .DATA.L     0\nL7187:",1)
    region('L5978:',line('ADD #24,R15'),lambda p:rename(p,
           {'R9':'R10','R10':'R12','R11':'R9','R12':'R11','FR13':'FR14','FR14':'FR13'}))
    sub('MOV R14,R4;FMOV.S FR12,FR4;MOV.L @R15+,R1;MOV R11,R5;ADD #32,R5;ADD #4,R14;MOV.L R0,@R1;MOV.W @R4+,R2;LDS R2,FPUL;FLOAT FPUL,FR3;FMUL FR4,FR3;FMOV.S FR3,@R5;MOV.W @R4,R3;LDS R3,FPUL;BRA L6953;ADD #4,R5',
        'MOV R14,R5;FMOV.S FR12,FR4;MOV R11,R4;ADD #32,R4;MOV.L @R15+,R1;ADD #4,R14;MOV.L R0,@R1;MOV.W @R5+,R2;LDS R2,FPUL;FLOAT FPUL,FR3;FMUL FR4,FR3;FMOV.S FR3,@R4;ADD #4,R4;MOV.W @R5,R3;LDS R3,FPUL;FLOAT FPUL,FR3;FMUL FR4,FR3;BRA L6953;FMOV.S FR3,@R4')
    part,n=re.subn(r"          \.RES\.W +1\nL7190:[^\n]*\n          \.DATA\.W     H'7FFF\n",
                   "L7190:\n          .DATA.W     H'7FFF\n          .DATA.W     0\n",part)
    assert n==1
    part=re.sub(r'\bL7190\+(2|6|10|14|18|22)\b',lambda m:'L7190+'+str(int(m[1])+2),part)
    # Keep the two late UV paths symmetric and join after completing both coordinates.
    a=part.index('L7193:');z=part.index('L7734:',a)
    b=part.index(line('MOV R14,R4'),a)
    x=part[b:z]
    post= '\n'.join([line('MOV R9,R4'),line('ADD #32,R4')])+'\n'
    assert x.count(post)==1
    x=x.replace(post,'')
    x=rename(x,{'R4':'R5','R5':'R4'})+post
    part=part[:b]+x+part[z:]
    a=part.index('L7736:');z=part.index('L7737:',a)
    x=part[a:z]
    old='L6953:'
    assert x.count(old)==1
    x=x.replace(old,'L6953Move:')
    marker=line('MOV.L @(12,R15),R4')
    x=x.replace(marker,'L6953:\n'+marker)
    part=part[:a]+x+part[z:]
    return part


def extend_unlit_near_strips(text, base):
    """Place the five native checked and near strips without separating their pools."""
    labels=("L2612","L2691","L2751","L2809","L2884","L2955")
    parts=[]
    for name,next_name in zip(labels,labels[1:]):
        start=text.index(name+":")
        end=text.index(next_name+":",start)
        parts.append(unlit_near_variants(name,text[start:end]))
    body=re.sub(r"(?m)^([ \t]*)\.RES\.W[ \t]+1[ \t]*$",r"\1.DATA.W     0","".join(parts))
    delay="          MOV.L       @R15+,R14\n"
    first="          .SECTION    V11,CODE,ALIGN=4\n"+delay+"L2612:"
    if base.count(first)!=1:
        raise ValueError("unexpected Ninja near strip prefix")
    names=labels[:-1]+("L7183","L7200")
    for name in names+("L998","L1026","L1053","L7208"):
        body=re.sub(r"\b"+name+r"\b","_us_njmodel_"+name,body)
    for old in ("V11","V12","V13"):
        lo=base.index(f"          .SECTION    {old},CODE,ALIGN=4\n")
        hi=base.index("          .SECTION",lo+1)
        base=base[:lo]+base[hi:]
    strip=base.index("          .SECTION    PSTRIP,CODE,ALIGN=4\n")
    strip_end=base.index("          .SECTION",strip+1)
    base=base[:strip_end]+delay+body+base[strip_end:]
    for name in names:
        base,n=re.subn(r"(?m)^[ \t]*\.IMPORT[ \t]+_us_njmodel_"+name+r"[ \t]*\n","",base)
        if n!=(0 if name in ("L2612","L2691","L2751") else 1):
            raise ValueError(f"unexpected Ninja unlit near entry/pool: {name}")
    return ("          .IMPORT     _us_njmodel_L1053\n"
            +"".join("          .EXPORT     _us_njmodel_"+n+"\n" for n in names)+base)


def unlit_tail_variants(label,part):
    """Preserve native strip initialization and packet scheduling."""
    def line(s):
        op, rest = s.split(' ',1) if ' ' in s else (s,'')
        return '          ' + op.ljust(12) + rest if rest else '          ' + op
    def sub(old,new,count=1):
        nonlocal part
        before='\n'.join(map(line,old.split(';')))
        after='\n'.join(map(line,new.split(';')))
        if not after:before+='\n'
        if part.count(before)!=count:raise ValueError(f"{label}: unexpected {old}: {part.count(before)}")
        part=part.replace(before,after)
    def swap(a,z,first,last):
        nonlocal part
        a=part.index(a);z=part.index(z,a)
        part=part[:a]+re.sub(r'\b(?:'+first+'|'+last+r')\b',
                          lambda m:last if m[0]==first else first,part[a:z])+part[z:]
    pool={'L2955':'L7211','L3017':'L7217','L3080':'L7222','L3143':'L7226'}[label]
    exp=r'(?m)^([ \t]+MOV\.L[ \t]+'+pool+r'\+4),R2([^\n]*\n[ \t]+EXTU\.W[ \t]+R3,R3\n[ \t]+TST[ \t]+)R2,R3'
    part,n=re.subn(exp,r'\1,R4\2R4,R3',part)
    if n!=1:raise ValueError(f"{label}: unexpected strip winding mask")
    if label=='L2955':return part
    if label in ('L3017','L3143'):
        # Separate the branch's flag store from the setup of the polygon counter.
        yes,done,pool,off=('L6053','L6054','L7214',44) if label=='L3017' else ('L6104','L6105','L7223',36)
        a=part.index(line('BT/S '+yes)); z=part.index(line(f'MOV.L {pool}+{off+4},R2'),a)
        setup=['BT '+yes,f"MOV.L {pool}+{off},R2; H'00008000",'BRA '+done,'NOP',
               yes+':','MOV #0,R2',done+':','MOV.L R2,@(16,R15)','MOV #0,R1']
        part=part[:a]+'\n'.join(s if s.endswith(':') else line(s) for s in setup)+'\n'+part[z:]
        sub('MOV.L R4,@(8,R15)','MOV.L R1,@(8,R15)')
        if label=='L3017':
            part=part.replace('L7214:',"          .DATA.L     0\nL7214:",1)
            swap(line('FMOV.S @(R0,R12),FR14'),line('FSUB FR2,FR3'),'FR13','FR14')
            swap('L6067:',line('TST R3,R3'),'FR13','FR14')
            return part
        part=part.replace('          MOV.L       L7223+20,R9; __nj_light_material_\n'
                          '          MOV.L       L7223+24,R3; L873\n',
                          '          MOV.L       L7223+24,R3; L873\n'
                          '          MOV.L       L7223+20,R9; __nj_light_material_\n',1)
        sub('FNEG FR12','')
        exp=r"(?m)^(          BT/S +L6107\n)          FLDI1 +FR15\n          MOV\.L +@R15,R3\n(          MOV\.W +L7226,R4[^\n]*\n)          FMOV\.S +FR12,FR15\n(          AND +R4,R3\n)"
        part,n=re.subn(exp,r'\1          FMOV.S      FR12,FR15\n\2          MOV.L       @R15,R3\n          FLDI1       FR15\n\3          FNEG        FR15\n',part)
        assert n==1
        sub('BF/S L6109;FLDI1 FR4','BF/S L6109;FMOV.S FR12,FR4')
        sub('BT L6109;FMOV.S FR12,FR4','BT L6109;FLDI1 FR4;FNEG FR4')
    # Copy the four material components after establishing both pointers.
    packet=r"(?m)^          MOV +R9,R5\n          MOV +(?P<addr>R1[0-3]),R4\n          ADD +#16,R5\n          ADD +#32,R4\n(?P<name>L\d+:)\n" + re.escape(
        "        FMOV.S      @R5+,FR3\n        FMOV.S      FR3,@R4\n"
        "        FMOV.S      @R5+,FR3\n        ADD         #4,R4\n        FMOV.S      FR3,@R4\n"
        "        ADD         #4,R4\n        FMOV.S      @R5+,FR3\n        FMOV.S      FR3,@R4\n"
        "        FMOV.S      @R5,FR2\n        ADD         #4,R4\n        FMOV.S      FR2,@R4\n")
    def native_packet(m):
        return ('\n'.join((line('MOV R9,R5'),line('ADD #16,R5'),m['name'],
                               '        FMOV.S      @R5+,FR3',line(f'MOV {m["addr"]},R4'),
                               line('ADD #32,R4'),'        FMOV.S      FR3,@R4'))+'\n'
                + ('        ADD         #4,R4\n        FMOV.S      @R5+,FR3\n        FMOV.S      FR3,@R4\n')*2
                +'        ADD         #4,R4\n        FMOV.S      @R5,FR2\n        FMOV.S      FR2,@R4\n')
    part,n=re.subn(packet,native_packet,part)
    if n!=5:raise ValueError(f"{label}: unlit packet block count {n}")
    return part


def extend_unlit_strip_tail(text, base):
    """Place the last unlit near/checked strips with their real next-pool references."""
    labels=("L2955","L3017","L3080","L3143","L992")
    parts=[]
    for name,next_name in zip(labels,labels[1:]):
        start=text.index(name+":")
        end=text.index(next_name+":",start)
        parts.append(unlit_tail_variants(name,text[start:end]))
    body=re.sub(r"(?m)^([ \t]*)\.RES\.W[ \t]+1[ \t]*$",r"\1.DATA.W     0","".join(parts))
    names=labels[:-1]+("L7208","L7218")
    for name in names+("L1071",):
        body=re.sub(r"\b"+name+r"\b","_us_njmodel_"+name,body)
    before=base.index("          .SECTION    V80,CODE,ALIGN=4\n")
    after=base.index("          .SECTION",before+1)
    base=base[:before]+base[after:]
    strip=base.index("          .SECTION    PSTRIP,CODE,ALIGN=4\n")
    strip_end=base.index("          .SECTION",strip+1)
    base=base[:strip_end]+body+base[strip_end:]
    for name in names:
        base,n=re.subn(r"(?m)^[ \t]*\.IMPORT[ \t]+_us_njmodel_"+name+r"[ \t]*\n","",base)
        if n!=(0 if name in ("L2955","L3017","L3080") else 1):
            raise ValueError(f"unexpected Ninja strip-tail entry/pool: {name}")
    return "".join("          .EXPORT     _us_njmodel_"+n+"\n" for n in names)+base


def constant_clip_variant(label,part):
    """Build native constant clip stack slots used by the two UV components."""
    if label=='L9000':
        return part
    def line(s):
        op, rest=s.split(' ',1)
        return '          '+op.ljust(12)+rest
    def sub(old,new):
        nonlocal part
        old='\n'.join(map(line,old.split(';')))
        new='\n'.join(map(line,new.split(';')))
        if part.count(old)!=1:
            raise ValueError(f"{label}: clip variant did not isolate {old!r}")
        part=part.replace(old,new)
    sub('ADD #-20,R15','ADD #-28,R15')
    sub('ADD #20,R15','ADD #28,R15')
    if label=='L3239':
        sub('ADD #8,R12','ADD #16,R12')
        sub('MOV #32,R0;MOV.L @R11,R1;FMOV.S @(R0,R1),FR5',
            'MOV #32,R0;MOV.L @R11,R1;MOV.L R1,@(12,R15);FMOV.S @(R0,R1),FR5')
        sub('MOV #16,R0;FMOV.S FR2,@(R0,R4);MOV #36,R0;MOV.L @R11,R1;ADD #1,R6;FMOV.S @(R0,R1),FR5',
            'MOV #16,R0;ADD #1,R6;FMOV.S FR2,@(R0,R4);MOV #36,R0;MOV.L @R11,R1;MOV.L R1,@(8,R15);FMOV.S @(R0,R1),FR5')
    else:
        assert label=='L3257'
        sub('ADD #8,R13','ADD #16,R13')
        sub('MOV #32,R0;MOV.L @R14,R1;FMOV.S @(R0,R1),FR5',
            'MOV #32,R0;MOV.L @R14,R1;MOV.L R1,@(12,R15);FMOV.S @(R0,R1),FR5')
        sub('FMOV.S @(R0,R1),FR3;MOV #16,R0;FSUB FR5,FR3;FMAC FR0,FR3,FR2;FMOV.S FR2,@(R0,R4);MOV #36,R0;MOV.L @R14,R1;ADD #1,R10;FMOV.S @(R0,R1),FR5',
            'FMOV.S @(R0,R1),FR3;FSUB FR5,FR3;FMAC FR0,FR3,FR2;MOV #16,R0;FMOV.S FR2,@(R0,R4);MOV #36,R0;MOV.L @R14,R1;ADD #1,R10;MOV.L R1,@(8,R15);FMOV.S @(R0,R1),FR5')
    return part


def extend_constant_clips(text, base):
    """Place constant UV clippers and the model draw wrapper before polygons."""
    labels=("L3239","L3257","__njDrawModel","L3278")
    parts=[]
    for label,next_label in zip(labels,labels[1:]):
        start=text.index(label+":")
        end=text.index(next_label+":",start)
        part=text[start:end]
        parts.append(constant_clip_variant(label,part) if label!="__njDrawModel" else part)
    body=re.sub(r"(?m)^([ \t]*)\.RES\.W[ \t]+1[ \t]*$",r"\1.DATA.W     0","".join(parts))
    delay="          LDS.L       @R15+,PR\n"
    if not body.endswith("          JMP         @R2\n"+delay):
        raise ValueError("unexpected Ninja model draw tail transfer")
    body=body[:-len(delay)]
    pad="          .SECTION    V81,CODE,ALIGN=4\n          .RES.W      1\nL3278:"
    if base.count(pad)!=1:
        raise ValueError("unexpected Ninja polygon renderer prefix")
    base=base.replace(pad,"          .SECTION    V81,CODE,ALIGN=4\n"+delay+"L3278:")
    for n in labels[:2]:
        body=re.sub(r"\b"+n+r"\b","_us_njmodel_"+n,body)
    section=base.index("          .SECTION    U2,CODE,ALIGN=4\n")
    end=base.index("          .SECTION",section+1)
    base=base[:end]+body+base[end:]
    for name in ("_us_njmodel_L3257","__njDrawModel"):
        base,n=re.subn(r"(?m)^[ \t]*\.IMPORT[ \t]+"+name+r"[ \t]*\n","",base)
        if n not in ((0,1) if name=="__njDrawModel" else (1,)):
            raise ValueError(f"unexpected Ninja clip entry: {name}")
    return ("          .IMPORT     _vtx2\n"
            "          .EXPORT     _us_njmodel_L3239\n"
            "          .EXPORT     _us_njmodel_L3257\n"
            "          .EXPORT     __njDrawModel\n"+base)


def smooth_polygon_clip_variant(label, part):
    if label != "L3363":
        return part

    def change(old, new, expected=1):
        nonlocal part
        if part.count(old) != expected:
            raise ValueError(f"Ninja smooth polygon compiler changed: {old}")
        part = part.replace(old, new)

    # Register allocation for color triples in the three polygon paths.
    for vertex in ("R11", "R10"):
        change(f"FMOV.S      @(R0,{vertex}),FR7", f"FMOV.S      @(R0,{vertex}),FR8")
    change("FMOV.S      FR7,FR3", "FMOV.S      FR8,FR3", 3)
    change("FMOV.S      @(R0,R4),FR8", "FMOV.S      @(R0,R4),FR7", 2)
    change("FMUL        FR8,FR2", "FMUL        FR7,FR2", 2)
    change("FMOV.S      @(R0,R6),FR7", "FMOV.S      @(R0,R6),FR6")
    change("EXTU.W      R7,R7\n          FMOV.S      FR8,FR3",
           "EXTU.W      R7,R7\n          FMOV.S      FR6,FR3")
    change("FMOV.S      @(R0,R4),FR6\n          MOV         #20,R0",
           "FMOV.S      @(R0,R4),FR7\n          MOV         #20,R0")
    change("FMUL        FR6,FR2", "FMUL        FR7,FR2")

    # Copy the vertex-loop cursor in the branch slot instead of adding to zero.
    change("MOV         #0,R4\n          MOV.L       @R3,R2\n          MOV         #-1,R11\n"
           "          EXTU.W      R5,R5\n          MOV         R13,R7",
           "MOV         R13,R7\n          MOV.L       @R3,R2\n          MOV         #-1,R11\n"
           "          EXTU.W      R5,R5")
    change("ADD         R12,R4", "MOV         R12,R4")
    return part


def extend_smooth_polygon_clip(text, base):
    """Continue V81 through the smooth polygon clip and join its pool in V82."""
    label, next_label = "L3363", "L3473"
    start = text.index(label + ":")
    end = text.index(next_label + ":", start)
    body = smooth_polygon_clip_variant(label, text[start:end])
    body = re.sub(r"(?m)^([ \t]*)\.RES\.W[ \t]+1[ \t]*$", r"\1.DATA.W     0", body)
    delay = "          MOV.L       @R15+,R14\n"
    if not body.endswith("          RTS\n" + delay):
        raise ValueError("unexpected Ninja smooth polygon clip epilogue")
    alias = "_us_njmodel_" + label
    body = body[:-len(delay)].replace(label + ":", alias + ":", 1)
    prefix = "          .SECTION    V82,CODE,ALIGN=4\n          .RES.W      1\n"
    if base.count(prefix + next_label + ":") != 1:
        raise ValueError("unexpected Ninja textured polygons prefix")
    base = base.replace(prefix, body + "          .SECTION    V82,CODE,ALIGN=4\n" + delay)
    base, n = re.subn(r"(?m)^([ \t]*)\.IMPORT([ \t]+" + alias + r"[ \t]*)$",
                      r"\1.EXPORT\2", base)
    if n != 1:
        raise ValueError("unexpected Ninja smooth polygon clip entry")
    return base


def textured_polygon_clip_variant(label, part):
    if label != "L3576":
        return part

    def change(text, old, new):
        if text.count(old) != 1:
            raise ValueError(f"Ninja textured polygon compiler changed: {old}")
        return text.replace(old, new)

    # Three distinct color products use different temporary FPU registers.
    for marker, r, candidate, wanted in (
        ("L6272", "R9", "6", "5"),
        ("L6287", "R9", "7", "6"),
        (None, "R3", "7", "5"),
    ):
        if marker is None:
            match = re.search(r"(?m)^          EXTU.W      R1,R1\n          SHLL2       R1\n"
                              r"          FMOV.S      @\(R0,R3\),FR7\n", part)
            if match is None:
                raise ValueError("Ninja textured polygon third color path changed")
            start = match.start()
        else:
            start = part.index(marker + ":")
        pivot = part.index("          FSUB        FR3,FR0\n", start)
        end = part.index("          FMUL        FR" + wanted + ",FR2\n", start)
        end = part.index("\n", end)+1
        stop = max(pivot, end)
        a = part[start:stop]
        for old, new in (
            (f"FMOV.S      @(R0,{r}),FR{candidate}",f"FMOV.S      @(R0,{r}),FR{wanted}"),
            (f"FMOV.S      FR{candidate},FR3",f"FMOV.S      FR{wanted},FR3"),
            (f"FMOV.S      @(R0,{'R7' if marker is None else 'R4'}),FR{wanted}",
             f"FMOV.S      @(R0,{'R7' if marker is None else 'R4'}),FR{candidate}"),
            (f"FMUL        FR{wanted},FR2",f"FMUL        FR{candidate},FR2"),
        ):
            a = change(a, old, new)
        part = part[:start] + a + part[stop:]

    part = change(part, "MOV         #0,R4\n          MOV.L       @R3,R2\n          MOV         #-1,R12\n"
                  "          EXTU.W      R5,R5\n          MOV         R11,R7",
                  "MOV         R11,R7\n          MOV.L       @R3,R2\n          MOV         #-1,R12\n"
                  "          EXTU.W      R5,R5")
    part = change(part, "BF/S        L6303\n          ADD         R10,R4",
                  "BF/S        L6303\n          MOV         R10,R4")
    return change(part, "          .ALIGN      4\nL7298:",
                  "          .ALIGN      4\n          .DATA.W     0,0\nL7298:")


def env_polygon_variant(label, part):
    if label != "L3754":
        return part
    key = ("          MOV.L       R4,@(24,R15)\n"
           "          MOVA        L7305+12,R0\n"
           "          MOV.W       L7305,R5   ; H'3FFF\n"
           "          MOV.W       @R4,R4\n")
    form = ("          MOV         R4,R5\n"
            "          MOV.L       R4,@(24,R15)\n"
            "          MOV.W       L7305,R4   ; H'3FFF\n"
            "          MOVA        L7305+12,R0\n"
            "          MOV.W       @R5,R5\n")
    if part.count(key)!=1:
        raise ValueError("Ninja smooth environment polygon prologue changed")
    prologue, tail = part.split("L5278:                           ; case label ",1)
    prologue = prologue.replace(key, form)
    key="          EXTU.W      R5,R0\n"
    assert prologue.count(key)==1
    prologue=prologue.replace(key,"          EXTU.W      R4,R0\n",1)
    key="          EXTU.W      R4,R0\n          AND"
    assert prologue.count(key)==1
    prologue=prologue.replace(key,"          EXTU.W      R5,R0\n          AND",1)
    key="          AND         R4,R5\n"
    assert prologue.count(key)==1
    prologue=prologue.replace(key,"          AND         R5,R4\n",1)
    key=("          .ALIGN      4\nL7305:                            \n"
         "          .DATA.W     H'3FFF\n          .DATA.W     H'4000\n")
    form=("          .ALIGN      4\n          .DATA.W     0\nL7305:                            \n"
          "          .DATA.W     H'3FFF\n          .DATA.W     H'4000\n          .DATA.W     0\n")
    if tail.count(key)!=1:
        raise ValueError("Ninja smooth environment polygon pool changed")
    prologue,tail=(re.sub(r"\bL7305\+(\d+)",lambda m:f"L7305+{int(m[1])+2}" if int(m[1])>=4 else m[0], text)
                   for text in (prologue,tail.replace(key,form,1)))
    return prologue+"L5278:                           ; case label "+tail


def extend_textured_polygon_clip(text, base):
    """Continue V82/V83 through the smooth textured clip and environment paths."""
    label, next_label = "L3576", "L3754"
    start = text.index(label + ":")
    end = text.index(next_label + ":", start)
    body = textured_polygon_clip_variant(label, text[start:end])
    body = re.sub(r"(?m)^([ \t]*)\.RES\.W[ \t]+1[ \t]*$", r"\1.DATA.W     0", body)
    alias = "_us_njmodel_" + label
    body = body.replace(label + ":", alias + ":", 1)
    for symbol in ("L848", "L850", "L992", "L998", "L2078", "L2161"):
        body = re.sub(r"\b" + symbol + r"\b", "_us_njmodel_" + symbol, body)
    prefix = "          .SECTION    V83,CODE,ALIGN=4\n"
    if base.count(prefix + next_label + ":") != 1:
        raise ValueError("unexpected Ninja environment polygons prefix")
    start = base.index(prefix)+len(prefix)
    end = base.index("          .SECTION",start)
    env = env_polygon_variant(next_label,base[start:end])
    env = re.sub(r"(?m)^([ \t]*)\.RES\.W[ \t]+1[ \t]*$", r"\1.DATA.W     0", env)
    base = base[:start-len(prefix)] + body + prefix + env + base[end:]
    base, n = re.subn(r"(?m)^([ \t]*)\.IMPORT([ \t]+" + alias + r"[ \t]*)$",
                      r"\1.EXPORT\2", base)
    if n != 1:
        raise ValueError("unexpected Ninja textured polygon clip entry")
    return base


def env_polygon_clip_variant(label, part):
    if label != "L3839":
        return part

    def change(text, old, new):
        if text.count(old) != 1:
            raise ValueError(f"Ninja environment clip compiler changed: {old}")
        return text.replace(old, new)

    # Retain the generated math, with the three US register allocations.
    for marker, va, vb, candidate, wanted in (
        ("L6361", "R10", "R9", "9", "8"),
        ("L6376", "R10", "R9", "6", "5"),
        ("L7333", "R6", "R4", "6", "7"),
    ):
        start = part.index(marker + ":")
        end = part.index("          FMUL        FR" + wanted + ",FR2\n", start)
        end = part.index("\n", end)+1
        a = part[start:end]
        for old, new in (
            (f"FMOV.S      @(R0,{va}),FR{candidate}",f"FMOV.S      @(R0,{va}),FR{wanted}"),
            (f"FMOV.S      FR{candidate},FR3",f"FMOV.S      FR{wanted},FR3"),
            (f"FMOV.S      @(R0,{vb}),FR{wanted}",f"FMOV.S      @(R0,{vb}),FR{candidate}"),
            (f"FMUL        FR{wanted},FR2",f"FMUL        FR{candidate},FR2"),
        ):
            a = change(a,old,new)
        part = part[:start] + a + part[end:]

    part = change(part, "MOV         #0,R4\n          MOV.L       @R3,R2\n          MOV         #-1,R12\n"
                  "          EXTU.W      R5,R5\n          MOV         R13,R7",
                  "MOV         R13,R7\n          MOV.L       @R3,R2\n          MOV         #-1,R12\n"
                  "          EXTU.W      R5,R5")
    return change(part, "BF/S        L6392\n          ADD         R11,R4",
                  "BF/S        L6392\n          MOV         R11,R4")


def extend_env_polygon_clip(text, base):
    """Continue V83 from the smooth environment polygons through their clip."""
    label, next_label = "L3839", "L3948"
    start = text.index(label + ":")
    end = text.index(next_label + ":", start)
    body = env_polygon_clip_variant(label, text[start:end])
    body = re.sub(r"(?m)^([ \t]*)\.RES\.W[ \t]+1[ \t]*$", r"\1.DATA.W     0", body)
    for symbol in ("L848", "L850", "L992", "L1026", "L1369", "L2237", "L2312",
                   label, "L7317"):
        body = re.sub(r"\b" + symbol + r"\b", "_us_njmodel_" + symbol, body)
    prefix = "          .SECTION    V84,CODE,ALIGN=4\n"
    if base.count(prefix + "L4088:") != 1:
        raise ValueError("unexpected Ninja flat polygon section")
    base = base.replace(prefix, body + prefix, 1)
    for symbol in (label, "L7317"):
        base, n = re.subn(r"(?m)^([ \t]*)\.IMPORT([ \t]+_us_njmodel_" + symbol + r"[ \t]*)$",
                          r"\1.EXPORT\2", base)
        if n != 1:
            raise ValueError(f"unexpected Ninja environment clip symbol: {symbol}")
    return base


def unlit_tex_polygon_clip_variant(label, part):
    if label != "L4354":
        return part

    def change(text, old, new):
        if text.count(old) != 1:
            raise ValueError(f"Ninja unlit texture clip compiler changed: {old}")
        return text.replace(old, new)

    for marker, va, vb, candidate, wanted in (
        ("L7422", "R4", "R9", "8", "7"),
        ("L6590", "R9", "R4", "8", "7"),
        ("L6602", "R10", "R7", "6", "7"),
    ):
        start = part.index(marker + ":")
        end = part.index("          FMUL        FR7,FR2\n", start)
        end = part.index("\n", end)+1
        a = part[start:end]
        for old, new in (
            (f"FMOV.S      @(R0,{va}),FR{candidate}",f"FMOV.S      @(R0,{va}),FR{wanted}"),
            (f"FMOV.S      FR{candidate},FR3",f"FMOV.S      FR{wanted},FR3"),
            (f"FMOV.S      @(R0,{vb}),FR{wanted if marker!='L6602' else '7'}",
             f"FMOV.S      @(R0,{vb}),FR{candidate}"),
            ("FMUL        FR7,FR2",f"FMUL        FR{candidate},FR2"),
        ):
            a = change(a,old,new)
        part = part[:start] + a + part[end:]

    part = change(part, "MOV         #0,R4\n          MOV.L       @R3,R2\n          MOV         R7,R6\n",
                  "MOV         R7,R6\n          MOV.L       @R3,R2\n          MOV         #-1,R10\n")
    part = change(part, "MOV         #-1,R10\n          BF/S        L6600\n          ADD         R11,R4\n",
                  "BF/S        L6600\n          MOV         R11,R4\n")
    part = change(part, "          .ALIGN      4\n          .RES.W      1\nL7428:                            \n"
                  "          .RES.W      1\n",
                  "          .ALIGN      4\nL7428:                            \n")
    return re.sub(r"\bL7428\+(2|6|10|14)\b",
                  lambda m:"L7428" if m[1]=="2" else f"L7428+{int(m[1])-2}",part)


def extend_unlit_tex_polygon_clip(text, base):
    """Place the unlit textured clip after its paired V85 polygon renderer."""
    label, next_label = "L4354", "L4507"
    start = text.index(label + ":")
    end = text.index(next_label + ":", start)
    body = unlit_tex_polygon_clip_variant(label, text[start:end])
    for symbol in ("L848", "L850", "L992", "L1053", "L2691", "L2751", label):
        body = re.sub(r"\b" + symbol + r"\b", "_us_njmodel_" + symbol, body)
    prefix = "          .SECTION    V85,CODE,ALIGN=4\n"
    suffix = "          .SECTION    V86,CODE,ALIGN=4\n"
    if base.count(prefix + "L4273:") != 1 or base.count(suffix + next_label + ":") != 1:
        raise ValueError("unexpected Ninja unlit textured polygon sections")
    start = base.index(prefix)
    end = base.index(suffix,start)
    body = re.sub(r"(?m)^([ \t]*)\.RES\.W[ \t]+1[ \t]*$", r"\1.DATA.W     0", base[start:end] + body)
    base = base[:start] + body + base[end:]
    base, n = re.subn(r"(?m)^([ \t]*)\.IMPORT([ \t]+_us_njmodel_" + label + r"[ \t]*)$",
                      r"\1.EXPORT\2", base)
    if n != 1:
        raise ValueError("unexpected Ninja unlit textured polygon clip entry")
    return base


def unlit_polygon_clip_variant(label, part):
    color_paths = {
        "L4700": (
            ("L6713", "R11", "R4", "8", "7"),
            ("L6723", "R10", "R4", "8", "4"),
            ("L6737", "R4", "R6", "7", "6"),
        ),
        "L4837": (
            ("L6775", "R11", "R4", "6", "4"),
            ("L6785", "R12", "R4", "5", "6"),
            ("L6799", "R6", "R7", "7", "6"),
        ),
    }
    if label not in color_paths:
        return part

    def change(text, old, new):
        if text.count(old) != 1:
            raise ValueError(f"Ninja unlit polygon clip compiler changed: {old}")
        return text.replace(old, new)

    for marker, va, vb, candidate, wanted in color_paths[label]:
        start = part.index(marker + ":")
        end = part.index("          FMUL        FR" + wanted + ",FR2\n", start)
        end = part.index("\n", end)+1
        a = part[start:end]
        for old, new in (
            (f"FMOV.S      @(R0,{va}),FR{candidate}",f"FMOV.S      @(R0,{va}),FR{wanted}"),
            (f"FMOV.S      FR{candidate},FR3",f"FMOV.S      FR{wanted},FR3"),
            (f"FMOV.S      @(R0,{vb}),FR{wanted}",f"FMOV.S      @(R0,{vb}),FR{candidate}"),
            (f"FMUL        FR{wanted},FR2",f"FMUL        FR{candidate},FR2"),
        ):
            a = change(a,old,new)
        part = part[:start] + a + part[end:]

    flags, cursor, skip = ("R11", "R12", "L6733") if label=="L4700" else ("R12", "R13", "L6795")
    part = change(part, "MOV         #0,R4\n          MOV.L       @R3,R2\n          MOV         R6,R7\n",
                  "MOV         R6,R7\n          MOV.L       @R3,R2\n"
                  f"          MOV         #-1,{flags}\n")
    return change(part, f"MOV         #-1,{flags}\n          BF/S        {skip}\n"
                  f"          ADD         {cursor},R4\n",
                  f"BF/S        {skip}\n          MOV         {cursor},R4\n")


def extend_unlit_polygon_clips(text, base):
    """Emit the environment clip and finish the neighboring unlit V87 section."""
    def section(label, next_label, symbols):
        start = text.index(label + ":")
        end = text.index(next_label + ":", start)
        body = unlit_polygon_clip_variant(label, text[start:end])
        for symbol in (*symbols, label):
            body = re.sub(r"\b" + symbol + r"\b", "_us_njmodel_" + symbol, body)
        return body

    env = section("L4700", "L4784", ("L848", "L850", "L992", "L1071", "L2955", "L3017"))
    unlit = section("L4837", "__njDrawModelSub", ("L848", "L850", "L3080"))
    pad = lambda body: re.sub(r"(?m)^([ \t]*)\.RES\.W[ \t]+1[ \t]*$", r"\1.DATA.W     0", body)
    prefix = "          .SECTION    V87,CODE,ALIGN=4\n"
    suffix = "          .SECTION    V88,CODE,ALIGN=4\n"
    if base.count(prefix + "L4784:") != 1 or base.count(suffix + "__njDrawModelSub:") != 1:
        raise ValueError("unexpected Ninja unlit polygon sections")
    start = base.index(prefix)
    end = base.index(suffix,start)
    base = (base[:start] + "          .SECTION    Q470,CODE,ALIGN=4\n" + pad(env)
            + pad(base[start:end] + unlit) + base[end:])
    for symbol in ("L4700", "L4837"):
        base, n = re.subn(r"(?m)^([ \t]*)\.IMPORT([ \t]+_us_njmodel_" + symbol + r"[ \t]*)$",
                          r"\1.EXPORT\2", base)
        if n != 1:
            raise ValueError(f"unexpected Ninja unlit polygon clip entry: {symbol}")
    return base


def extend_model_wrappers(text, base):
    """Join the public Ninja wrappers and their shared native literal pools."""
    def span(begin, end):
        start = text.index("\n" + begin + ":") + 1
        return text[start:text.index("\n" + end + ":", start) + 1]

    v88 = "          .SECTION    V88,CODE,ALIGN=4\n"
    v8a = "          .SECTION    V8A,CODE,ALIGN=4\n"
    v8b = "          .SECTION    V8B,CODE,ALIGN=4\n"
    # Native pool symbols have already been named by the original recipe.
    a = span("__njDrawObject", "__njDrawObjectSub")
    a = re.sub(r"\bL7540\b","_us_njmodel_L7540",a)
    b = span("_njDrawModel", "_njDrawObjectSub")
    b = re.sub(r"\bL7551\b","_us_njmodel_L7551",b)
    delay = "          NOP\n"
    if not b.endswith("          RTS\n" + delay):
        raise ValueError("unexpected public Ninja model wrapper delay slot")
    start = base.index(v88)
    middle = base.index(v8a,start)
    end = base.index(v8b,middle)
    if not base[end:].startswith(v8b + "          .RES.W      1\n_njDrawObjectSub:"):
        raise ValueError("unexpected public Ninja object wrapper entry")
    first = re.sub(r"(?m)^([ \t]*)\.RES\.W[ \t]+1[ \t]*$", r"\1.DATA.W     0", base[start:middle])
    base = (base[:start] + first + a + base[middle:end] + b[:-len(delay)]
            + v8b + delay + base[end+len(v8b+"          .RES.W      1\n"):])
    for name in ("_njCalcModel", "_njDrawModelSub"):
        base,n = re.subn(r"(?m)^[ \t]*\.IMPORT[ \t]+" + name + r"[ \t]*\n","",base)
        if n>1:
            raise ValueError(f"unexpected public Ninja model wrapper symbol: {name}")
    return ("          .EXPORT     __njDrawObject\n"
            "          .EXPORT     _njDrawModel\n"
            "          .EXPORT     _njCalcModel\n"
            "          .EXPORT     _njDrawModelSub\n"
            "          .EXPORT     _njDrawObject\n" + base)


def print_debug_sections(text):
    """Historic US layout for the Ninja debug text entry points."""
    def section(a,b):
        start=text.index("\n"+a+":")+1
        end=text.index("\n"+b+":",start)+1 if not b.lstrip().startswith(".") else text.index(b,start)
        return text[start:end]

    setup=section("_njInitPrint","_njCharacter")
    init_pool=section("L1017","L984")
    init_pool,n=re.subn(r"(?m)^          \.RES\.W      1\n","",init_pool)
    if n!=1:
        raise ValueError("unexpected Ninja print initialization pool")
    setup=re.sub(r"\bL1017\+(\d+)",lambda m:f"L1017+{int(m[1])-2}" if int(m[1])>=6 else m[0],setup)

    chars=section("_njPrintC","_njPrintD")
    key="L1018:                            \n          .DATA.L     H'3D800000\n"
    if chars.count(key)!=1:
        raise ValueError("unexpected Ninja print glyph pool")
    # 1/1024 border, 1/16 cell, and 63/1024 texture span prevent sampling across glyphs.
    chars=chars.replace(key,"          .DATA.W     0\n          .DATA.L     H'3A800000\n"
                        +key+"          .DATA.L     H'3D7C0000\n")
    chars=re.sub(r"\bL1018\+(\d+)",lambda m:f"L1018+{int(m[1])+4}" if int(m[1])>=4 else m[0],chars)
    floats=section("_njPrintF","_njPrint")
    floats=floats.replace("\nL1024:","\n          .ALIGN      4\nL1024:",1)
    data=text.index("          .SECTION    D,DATA,ALIGN=4\n")
    fmt=section("_njPrint","          .SECTION    D,")
    code=("          .SECTION    PD0,CODE,ALIGN=4\n"+setup+init_pool+
          "          .SECTION    PDC,CODE,ALIGN=4\n          .RES.W      1\n"+chars+
          "          .SECTION    PDF,CODE,ALIGN=4\n"+floats+
          "          .SECTION    PDP,CODE,ALIGN=4\n"+fmt+
          "          .DATA.W     0,0\n"+text[data:])
    used=set(re.findall(r"\b[_A-Za-z]\w*\b",re.sub(r";[^\n]*","",code)))
    defined=set(re.findall(r"(?m)^(\w+):",code))
    direct=re.findall(r"(?m)^[ \t]*\.(IMPORT|EXPORT)[ \t]+(\w+)[ \t]*$",text)
    head="".join(f"          .{op:<10} {name}\n" for op,name in direct
                 if (op=="IMPORT" and name in used) or (op=="EXPORT" and name in defined))
    if "_njCharacter" not in used or "_njCharacter" in defined:
        raise ValueError("unexpected Ninja glyph renderer call placement")
    return head+"          .IMPORT     _njCharacter\n"+code


def print_hex_variant(t):
    def c(old,new):
        nonlocal t
        if t.count(old)!=1:
            raise ValueError(f'Ninja print hex assembly changed: {old}')
        t=t.replace(old,new)

    before="""          MOV.L       L1022+60,R12; L867
          LDS         R10,FPUL
          EXTS.W      R4,R4
          MOV         R0,R1
          ADD         #32,R1
          MOV.L       R1,@R14
          MOV         R6,R13
          FLOAT       FPUL,FR3
          FMOV.S      @R12,FR2
          ADD         #-1,R13
          MOV         R13,R11
          CMP/PZ      R13
          SHLL2       R11
          FMUL        FR2,FR3
          FTRC        FR3,FPUL
          FMOV.S      @R12,FR3
          STS         FPUL,R10
          LDS         R4,FPUL
          FLOAT       FPUL,FR2
          FMUL        FR3,FR2
          FTRC        FR2,FPUL
          STS         FPUL,R1
          MOV.W       R1,@R15
"""
    after="""          MOV.L       L1022+60,R11; L867
          LDS         R10,FPUL
          MOV         R0,R1
          ADD         #32,R1
          MOV         R6,R12
          MOV.L       R1,@R14
          EXTS.W      R4,R1
          FLOAT       FPUL,FR3
          FMOV.S      @R11,FR2
          ADD         #-1,R12
          MOV         R12,R13
          CMP/PZ      R12
          SHLL2       R13
          FMUL        FR2,FR3
          FTRC        FR3,FPUL
          STS         FPUL,R10
          LDS         R1,FPUL
          FLOAT       FPUL,FR3
          FMUL        FR2,FR3
          FTRC        FR3,FPUL
          STS         FPUL,R0
          MOV.W       R0,@(4,R15)
"""
    c(before,after)
    c("MOV.L       R5,@(4,R15)", "MOV.L       R5,@R15")
    c("MOV.L       @(4,R15),R9\n          NEG         R11,R3",
      "MOV.L       @R15,R9\n          NEG         R13,R3")
    c("MOV.W       @R15,R5\n          AND         R8,R9",
      "MOV         R15,R3\n          ADD         #4,R3\n          AND         R8,R9\n"
      "          MOV.W       @R3,R5")
    c("FMOV.S      @R12,FR3\n          LDS         R10,FPUL\n          ADD         #-1,R13\n          CMP/PZ      R13",
      "FMOV.S      @R11,FR3\n          LDS         R10,FPUL\n          ADD         #-1,R12\n          CMP/PZ      R12")
    c("ADD         #-4,R11", "ADD         #-4,R13")
    c("L1022:", "          .DATA.W     0\nL1022:")
    return t


def print_debug_extended_source(text):
    """Match the unsigned glyph and hexadecimal cursor used by the US SDK."""
    old="""    col = ch % FONT_COLUMNS;
    row = ch / FONT_COLUMNS;
    left = col * FONT_CELL;
    top = row * FONT_CELL;
    right = left + FONT_CELL;
    bottom = top + FONT_CELL;"""
    adjusted="""    col = ch & (FONT_COLUMNS - 1);
    row = ch >> 4;
    left = 1.0F / 1024.0F + col * FONT_CELL;
    top = 1.0F / 1024.0F + row * FONT_CELL;
    right = left + (FONT_CELL - 1.0F / 1024.0F);
    bottom = top + (FONT_CELL - 1.0F / 1024.0F);"""
    if text.count(old)!=1:
        raise ValueError("unexpected Ninja glyph source")
    text=text.replace(old,adjusted)
    start=text.index("void njPrintH(")
    end=text.index("/* print val",start)
    body=text[start:end]
    old="""    Sint16 y;
    Int d;
    Int i;"""
    new="""    volatile Sint16 y;
    Int d;
    Int i;
    Int shift;"""
    if body.count(old)!=1:
        raise ValueError("unexpected Ninja hexadecimal cursor variables")
    body=body.replace(old,new)
    old="""    for (i = digit - 1; i >= 0; i--) {
        d = (val >> (i * 4)) & 0xf;"""
    new="""    i = digit - 1;
    for (shift = i * 4; i >= 0; i--, shift -= 4) {
        d = (val >> shift) & 0xf;"""
    if body.count(old)!=1:
        raise ValueError("unexpected Ninja hexadecimal cursor loop")
    return text[:start]+body.replace(old,new)+text[end:]


def print_decimal_variant(t):
    """Use the US decimal cursor registers and pool scheduling."""
    def change(text, old,new):
        if text.count(old)!=1:
            raise ValueError(f'Ninja print decimal assembly changed: {old}')
        return text.replace(old,new)
    draw=t.index("          MOV         R4,R9\n")
    switch=t.index("L987:",draw)
    emit=t.index("L990:",switch)
    close=t.index("L988:",emit)
    # The US cursor occupies R11; R9 caches the 1000 divisor instead of R11 caching 10.
    xreg=lambda s:re.sub(r"\bR9\b","R11",s)
    t=t[:draw]+xreg(t[draw:switch])+t[switch:emit]+xreg(t[emit:close])+t[close:]
    old="""          MOV.L       L1018+64,R8; H'00989680
          CMP/PL      R10
          BT/S        L1019
          MOV         #10,R11
"""
    cur="""          MOV.W       L1018,R9   ; 1000
          CMP/PL      R10
          MOV.L       L1018+64,R8; H'00989680
          BT          L1019
"""
    t=change(t,old,cur)
    # Move the first group of long literals above all switch arms. Keep the two
    # runtime division addresses with the second pool.
    p=t.index("L1018:")
    q=t.index("L975:",p)
    first=t[p:q]
    first=re.sub(r"(?m)^([ \t]*\.DATA\.L[ \t]+)__(?:mod|div)ls\n","",first)
    first=first.replace("\n","\n          .DATA.W     H'03E8\n",1)
    t=t[:p]+t[q:]
    t=change(t,"\nL972:", "\n"+first+"L972:")
    t=re.sub(r"\bL1018\+(\d+)",lambda m:
             {68:"L1020+2",72:"L1020+6"}.get(int(m[1]),f"L1018+{int(m[1])+2}"),t)
    t=re.sub(r"\bL1018,R([023])\b",r"L1018+2,R\1",t)
    # Keep the division helpers together after the last return.
    p=t.index("L1020:")
    assert t.count("          .DATA.W     H'03E8\n")==2
    t=t[:p]+change(t[p:],"          .DATA.W     H'03E8\n          .DATA.W     H'2710\n",
                   "          .DATA.W     H'2710\n          .DATA.L     __modls\n")
    t=change(t,"          MOV         R11,R0\n          BRA         L990",
             "          MOV         #10,R0\n          BRA         L990")
    t=change(t,"          MOV         R11,R0\n          MOV         R0,R2",
             "          MOV         #10,R0\n          MOV         R0,R2")
    old="""          MOV.L       L1020+4,R2 ; __divls
          MOV.W       L1020,R0   ; H'03E8
          JSR         @R2
          MOV         R13,R1
          MOV.W       L1020,R3   ; H'03E8
          BRA         L1015
          MOV         R0,R14
"""
    new="""          MOV.L       L1020+4,R2 ; __divls
          MOV         R13,R1
          JSR         @R2
          MOV         R9,R0
          MOV         R0,R14
          BRA         L1014
          MUL.L       R9,R14
"""
    t=change(t,old,new)
    t=change(t,"          BRA         L1015\n          NOP\nL978:",
             "          BRA         L1014\n          MUL.L       R3,R14\nL978:")
    # Keep the divisor 10000 at pool start. The remaining old pool references
    # follow the new 32-bit mod helper pointer.
    t=re.sub(r"\bL1020\+(\d+)",lambda m:
             ("L1020" if int(m[1])==2 else f"L1020+{int(m[1])+2}") if int(m[1]) not in (6,) else m[0],t)
    t=change(t,"MOV.L       L1020,R3; __modls","MOV.L       L1020+2,R3; __modls")
    return t


def print_debug_extended_sections(text, *, decimal=False):
    """Place the shared native glyph, binary and hexadecimal pools."""
    def section(a,b):
        start=text.index("\n"+a+":")+1
        end=text.index("\n"+b+":",start)+1 if not b.lstrip().startswith(".") else text.index(b,start)
        return text[start:end]

    before=section("_njInitPrint","_njCharacter")
    glyphs=section("_njCharacter","_njPrintD")
    if decimal:
        glyphs+=print_decimal_variant(section("_njPrintD","_njPrintB"))
    # Explicitly materialize the two-byte compiler pool pad, not the unclaimed decimal function.
    glyphs=re.sub(r"(?m)^([ \t]*)\.RES\.W[ \t]+1[ \t]*$",r"\1.DATA.W     0",glyphs)
    binary=section("_njPrintB","_njPrintH")
    hexd=print_hex_variant(section("_njPrintH","_njPrintF"))
    floats=section("_njPrintF","_njPrint")
    floats=floats.replace("\nL1023:","\n          .ALIGN      4\nL1023:",1)
    data=text.index("          .SECTION    D,DATA,ALIGN=4\n")
    fmt=section("_njPrint","          .SECTION    D,")
    code=("          .SECTION    PD0,CODE,ALIGN=4\n"+before+glyphs+
          "          .SECTION    PDB,CODE,ALIGN=4\n"+binary+hexd+
          "          .SECTION    PDF,CODE,ALIGN=4\n"+floats+
          "          .SECTION    PDP,CODE,ALIGN=4\n"+fmt+
          "          .DATA.W     0,0\n"+text[data:])
    used=set(re.findall(r"\b[_A-Za-z]\w*\b",re.sub(r";[^\n]*","",code)))
    defined=set(re.findall(r"(?m)^(\w+):",code))
    direct=re.findall(r"(?m)^[ \t]*\.(IMPORT|EXPORT)[ \t]+(\w+)[ \t]*$",text)
    head="".join(f"          .{op:<10} {name}\n" for op,name in direct
                 if (op=="IMPORT" and name in used) or (op=="EXPORT" and name in defined))
    return head+code


def camera_us_sections(text):
    """Insert the US camera's acos range guards and move native literal pools."""
    def change(old,new):
        nonlocal text
        if text.count(old)!=1:
            raise ValueError(f"Ninja camera compiler source changed: {old}")
        text=text.replace(old,new)

    # Clamp the pitch cosine to [-1,1] before acos.
    change("""        FSRRA       FR11
        JSR         @R3
        FMUL        FR11,FR4
""","""        FSRRA       FR11
        FMUL        FR11,FR4
        FLDI1       FR2
        FCMP/GT     FR2,FR4
        BF          ?pitch_lo
        BRA         ?pitch_acos
        FLDI1       FR4
        .DATA.W     H'0000
?unit:
        .DATA.L     __unit_matrix_
?camera_matrix:
        .DATA.L     __nj_camera_matrix_
?rotate_z:
        .DATA.L     _njRotateZ
?acosf:
        .DATA.L     _acosf
?pitch_lo:
        FNEG        FR2
        FCMP/GT     FR4,FR2
        BF          ?pitch_acos
        FMOV.S      FR2,FR4
?pitch_acos:
        JSR         @R3
        NOP
""")

    # A zero horizontal projection has no yaw; otherwise apply the same clamp.
    change("""        MOV.L       ?acosf,R3
        FMOV.S      FR15,FR4
        FSRRA       FR4
        JSR         @R3
        FMUL        FR14,FR4
        MOVA        ?radian_to_angle,R0
        FMOV.S      @R0,FR3
        MOV.L       ?angle_mask,R2
""","""        FLDI0       FR2
        FCMP/EQ     FR2,FR15
        BT          ?translate_eye
        MOV.L       ?yaw_acos_proc,R3
        FMOV.S      FR15,FR4
        FSRRA       FR4
        FMUL        FR14,FR4
        FLDI1       FR2
        FCMP/GT     FR2,FR4
        BF          ?yaw_lo
        BRA         ?yaw_acos
        FLDI1       FR4
        .DATA.W     H'0000
?angle_mask:
        .DATA.L     H'0000FFFF
?rotate_x:
        .DATA.L     _njRotateX
?yaw_acos_proc:
        .DATA.L     _acosf
?yaw_lo:
        FNEG        FR2
        FCMP/GT     FR4,FR2
        BF          ?yaw_acos
        FMOV.S      FR2,FR4
?yaw_acos:
        JSR         @R3
        NOP
        MOVA        ?radian_to_angle,R0
        FMOV.S      @R0,FR3
        MOV.L       ?yaw_angle_mask,R2
""")
    change("        MOV.L       ?translate,R3\n","?translate_eye:\n        MOV.L       ?translate,R3\n")
    change("        MOV.L       ?base_matrix,R13\n        MOV.L       ?unit,R5\n",
           "        MOV.L       ?base_matrix,R13\n        MOV.L       ?unit_tail,R5\n")
    # Later copy/scale and clip-plane update use their own pool.
    change("""        MOV.L       @R15+,R14
        .DATA.W     H'0000
?unit:
        .DATA.L     __unit_matrix_
?camera_matrix:
        .DATA.L     __nj_camera_matrix_
?rotate_z:
        .DATA.L     _njRotateZ
?acosf:
        .DATA.L     _acosf
?angle_mask:
        .DATA.L     H'0000FFFF
?rotate_x:
        .DATA.L     _njRotateX
""","""        MOV.L       @R15+,R14
?yaw_angle_mask:
        .DATA.L     H'0000FFFF
""")
    change("?current_matrix:\n", "?unit_tail:\n        .DATA.L     __unit_matrix_\n?current_matrix:\n")
    change("          NOP\n          .END\n","          NOP\n          .DATA.L     0\n          .END\n")
    return text


def dma_us_tail_sections(text):
    """Keep the native Kamui queue-poll, wait and direct transfer tail."""
    start=text.index("\n_kmiQueryFinishDMA:")+1
    start_data=text.index("          .SECTION    B,DATA,ALIGN=4\n",start)
    body=text[start:start_data]

    def change(old,new):
        nonlocal body
        if body.count(old)!=1:
            raise ValueError(f"Kamui DMA tail changed: {old}")
        body=body.replace(old,new)

    change("""          MOV.L       L520+4,R6  ; L406
          MOV.W       L520,R10   ; H'0200
          MOV.L       R9,@-R15
          MOV         R6,R7
          ADD         R6,R10
          MOV.L       R8,@-R15
          MOV.W       L520+2,R14 ; H'0100
          MOV         #8,R9
          CMP/HS      R10,R7
          MOV         R6,R5
          MOV         R6,R12
          MOV         #0,R8
""","""          MOV         #8,R10
          MOV.L       R9,@-R15
          MOV         #0,R9
          MOV.L       R8,@-R15
          MOV.W       L520,R8    ; H'0200
          MOV.L       L520+4,R6  ; L406
          MOV.W       L520+2,R14 ; H'0100
          ADD         R6,R8
          MOV         R6,R7
          CMP/HS      R8,R7
          MOV         R6,R5
          MOV         R6,R12
""")
    change("          MOV         R8,R0\nL505:", "          MOV         R9,R0\nL505:")
    change("          CMP/HS      R9,R0\n","          CMP/HS      R10,R0\n")
    change("          CMP/HS      R10,R7\n","          CMP/HS      R8,R7\n")

    # US objects fill 32-byte code alignment using the linker's halfword pad.
    marker="          .ALIGN      32\n"
    if body.count(marker)!=3:
        raise ValueError("Kamui DMA tail alignment inventory changed")
    blocks=body.split(marker)
    padding=lambda count:"          .DATA.W     "+",".join(["H'0900"]*count)+"\n"
    body=blocks[0]+padding(6)+blocks[1]+padding(12)+blocks[2]+padding(5)+blocks[3]
    change("          .RES.W      1\n","          .DATA.W     0\n")
    body+="          .DATA.L     "+",".join(["0"]*7)+"\n"
    decl="".join(f"          .EXPORT     {n}\n" for n in
                 ("_kmiQueryFinishDMA", "_kmiWaitForFinishDMA", "_kmiCh2DMAtoTA"))
    return decl+"          .SECTION    P,CODE,ALIGN=4\n"+body+text[start_data:]


def dma_us_selected_sections(text):
    """Build the queue initializer and DMA completion tail from native source."""
    start=text.index("\n_kmiInitializeDMA:")+1
    end=text.index("\n_kmiDMAHazardReset:",start)+1
    init=text[start:end]

    def c(old,new):
        nonlocal init
        if init.count(old)!=1:
            raise ValueError(f"Kamui DMA initializer changed: {old}")
        init=init.replace(old,new)

    c("                                 ; frame size=0\n",
      "                                 ; frame size=8\n"
      "          MOV.L       R13,@-R15\n          ADD         #-4,R15\n")
    c("          MOV.L       L515+60,R6 ; L406\n",
      "          MOV.L       L515+60,R13; L406\n          MOV         #8,R7\n")
    c("""          MOV         R6,R7
          MOV.L       L515+44,R5 ; L409
          MOV.L       L515+48,R3 ; L408
""","""          MOV.L       L515+44,R5 ; L409
          MOV.W       L515+2,R6  ; H'0100
          MOV.L       L515+48,R3 ; L408
""")
    begin=init.index("          MOV.W       L515+2,R0")
    end=init.index("L515:",begin)
    init=init[:begin]+"""          MOV.L       R2,@R1
          MOV         R13,R1
          ADD         R6,R1
          MOV.L       R13,@R15
L477:
          MOV         R1,R2
          MOV         R13,R3
          ADD         R5,R2
          ADD         R5,R3
          ADD         #32,R5
          MOV.L       R4,@(24,R3)
          CMP/HS      R6,R5
          BF/S        L477
          MOV.L       R7,@(24,R2)
          ADD         #4,R15
          RTS
          MOV.L       @R15+,R13
          .DATA.W     H'0900,H'0900,H'0900,H'0900,H'0900,H'0900,H'0900,H'0900
"""+init[end:]
    tail=dma_us_tail_sections(text)
    key="          .SECTION    P,CODE,ALIGN=4\n"
    pos=tail.index(key)
    return ("          .EXPORT     _kmiInitializeDMA\n"+tail[:pos]+
            "          .SECTION    P0,CODE,ALIGN=4\n"+init+tail[pos:])


import re

def kamui_driver_us_init(text):
    """US 3.2.6.2 driver setup and alignment; preserve native local data/relocs."""
    a=text.index("\n_kmiInitializeDriver:")+1
    z=text.index("\n_kmiReleaseHardware:",a)+1
    body=text[a:z]
    def change(old,new):
        nonlocal body
        if body.count(old)!=1:
            raise ValueError(f"Kamui driver init source changed: {old}")
        body=body.replace(old,new)
    def replace_span(start,end,new):
        nonlocal body
        i=body.index(start)
        j=body.index(end,i+len(start))
        body=body[:i]+new+body[j:]
    def fill(n):
        return "          .DATA.W     "+",".join(["H'0900"]*n)+"\n"

    change("          MOV.L       R9,@-R15\n          STS.L       PR,@-R15\n",
           "          MOV.L       R9,@-R15\n          MOV.L       R8,@-R15\n          STS.L       PR,@-R15\n")
    # The version record is the US extension's trailing 20 bytes. The five
    # stores identify Kamui 3.2.6.2 and point to the compiler-produced notice.
    replace_span("          MOV.L       L482+16,R4", "          MOV.L       L482+56,R5","""          MOV.L       L482+16,R4
          MOV         #3,R3
          MOV         #6,R2
          MOV.L       L482+8,R1
          MOV.L       R3,@R4
          MOV         #2,R5
          MOV.L       L482+20,R3
          MOV.L       R5,@(4,R4)
          MOV.L       R2,@(8,R4)
          MOV         R4,R2
          MOV.L       R5,@(12,R4)
          MOV.L       R3,@(16,R4)
          MOV.L       R4,@R1
          MOV.L       L482+24,R3
          MOV         #0,R14
          MOV.L       R14,@R3
          MOV.L       L482+28,R2
          MOV.L       R14,@R2
          ADD         #60,R1
          MOV.L       R14,@R1
          ADD         #28,R3
          MOV.L       R14,@R3
          MOV.L       L482+36,R1
          ADD         #28,R2
          JSR         @R1
          MOV.L       R14,@R2
          MOV.L       L482+40,R3
          MOV.L       R14,@R3
          MOV.L       L482+44,R2
          MOV.L       R14,@R2
""")
    change("""          MOV.L       L482+60,R2 ; H'000001E4+_kmiDeviceExtension
          ADD         #-1,R0
          MOV.L       R0,@R2
          MOV         R2,R1
          MOV.L       @R1,R3
          MOV.L       L482+64,R0 ; H'000001E0+_kmiDeviceExtension
          MOV.L       R3,@R0
          MOV.L       L482+72,R3 ; H'00000014+_kmiDeviceExtension
          MOV.L       L482+68,R2 ; H'00010000
          MOV.L       R2,@R3
          MOV.L       L482+80,R2 ; H'00000018+_kmiDeviceExtension
          MOV.L       L482+76,R4 ; H'00800000
          MOV.L       R4,@R2
""","""          MOV.L       L482+60,R3
          ADD         #-1,R0
          MOV.L       R0,@R3
          MOV         R3,R1
          MOV.L       @R1,R2
          MOV.L       L482+64,R0
          MOV.L       R2,@R0
          MOV.L       L482+72,R2
          MOV.L       L482+68,R3
          MOV.L       R3,@R2
          MOV.L       L482+80,R3
          MOV.L       L482+76,R4
          MOV.L       R4,@R3
""")
    change("""          MOV.L       L482+88,R3 ; H'000001C8+_kmiDeviceExtension
          MOV.L       R14,@R3
          MOV.L       L482+92,R2 ; H'000001C4+_kmiDeviceExtension
          MOV.L       R14,@R2
""","""          MOV.L       L482+88,R2
          MOV.L       R14,@R2
          MOV.L       L482+92,R3
          MOV.L       R14,@R3
""")
    replace_span("          MOV.L       L482+100,R0","          MOV.L       L482+112,R5","""          MOV.L       L482+100,R0
          MOV         #3,R2
          MOV.L       R2,@R0
          MOV.L       L482+108,R1
          MOV         #1,R3
          MOV.L       L482+104,R2
          JSR         @R1
          MOV.L       R3,@R2
""")
    change("          MOV.L       R0,@(4,R15)\n          JSR         @R13\n          MOV         R12,R4\n          MOV.L       L482+128,R5",
           "          MOV.L       R0,@(8,R15)\n          JSR         @R13\n          MOV         R12,R4\n          MOV.L       L482+128,R5")
    change("          MOV.L       R0,@(8,R15)\n          JSR         @R13\n          MOV         R12,R4\n          MOV.L       L482+132,R5",
           "          MOV.L       R0,@(4,R15)\n          JSR         @R13\n          MOV         R12,R4\n          MOV.L       L482+132,R5")

    # Align each buffer to its existing allocation granularity, then calculate
    # the offsets of the two tile-accelerator banks.
    replace_span("          MOV.L       @(8,R15),R6","L482:", """          MOV.L       @(4,R15),R6
          MOV         R0,R5
          MOV.L       @R15,R4
          SHLR8       R5
          MOV.L       @(8,R15),R11
          SHLR8       R6
          SHLR8       R4
          MOV.L       L482+136,R2
          SHLR8       R11
          SHLR2       R6
          SHLR2       R11
          SHLR2       R4
          SHLR2       R5
          SHLR        R11
          SHLL8       R11
          SHLL2       R11
          SHLL        R11
          SHLR        R6
          SHLL8       R6
          SHLL2       R6
          SHLL        R6
          SHLR        R4
          SHLL8       R4
          SHLL2       R4
          SHLL        R4
          SHLR        R5
          SHLL8       R5
          SHLL2       R5
          SHLL        R5
          MOV.L       R4,@R2
          MOV.L       L482+140,R3
          MOV.L       R5,@R3
          MOV         R11,R7
          ADD         R6,R7
          ADD         R7,R4
          MOV.L       L482+144,R8
          MOV.L       L482+148,R10
          MOV         R14,R6
          MOV.L       R4,@R15
          MOV         R14,R4
          MOV         R14,R5
          BRA         Kbank_check
          MOV         #32,R9
"""+fill(10))
    change("          .DATA.L     _kmiVersionInfo\n","          .DATA.L     H'000004D0+_kmiDeviceExtension\n")
    change("          .DATA.L     H'0000003C+_kmiDeviceExtension\n","")
    change("          .DATA.L     H'0000006C+_kmiDeviceExtension\n          .ALIGN      32\n",fill(6))
    body=re.sub(r"\bL482\+(\d+)",lambda m:f"L482+{int(m[1])-4}" if int(m[1])>=36 else m[0],body)

    replace_span("L481:","          MOV.L       L483+4,R3", """L481:
          MOV.L       L483first,R0
          MOV.L       R5,@(R0,R4)
          MOV         R5,R2
          MOV         R0,R3
          ADD         R11,R2
          ADD         R4,R3
          MOV.L       R2,@(4,R3)
          MOV         R5,R2
          MOV         R0,R3
          ADD         R7,R2
          ADD         R4,R3
          MOV.L       R2,@(8,R3)
          MOV.L       @R15,R2
          MOV         R0,R3
          ADD         R4,R3
          ADD         R5,R2
          MOV.L       R2,@(12,R3)
          MOV         R8,R3
          MOV.L       L483,R0
          SUB         R5,R3
          MOV.L       R3,@(R0,R6)
          ADD         #16,R4
          ADD         R10,R5
          ADD         #4,R6
Kbank_check:
          CMP/HS      R9,R4
          BF          L481
""")
    change("""          MOV.L       L483+36,R5 ; L439
          MOV.L       L483+40,R4 ; L438
          MOV.L       L483+28,R1 ; H'00000428+_kmiDeviceExtension
          MOV.L       L483+32,R6 ; H'ACC00000
          JSR         @R13
          MOV.L       R9,@R1
""","""          MOV.L       L483+36,R5
          MOV         #1,R1
          MOV.L       L483+40,R4
          MOV.L       L483+32,R6
          MOV.L       L483+28,R0
          JSR         @R13
          MOV.L       R1,@R0
""")
    change("          MOV         R11,R6\n","          MOV         R10,R6\n")
    replace_span("          MOV.L       L483+92,R1","          MOV.L       L483+108,R3","""          MOV.L       L483+92,R0
          MOV         #1,R1
          MOV.L       R1,@R0
          MOV.L       L483+96,R1
          MOV         #15,R2
          MOV.L       R2,@R1
          MOV.L       @R1,R3
          OR          R14,R3
          MOV.L       R3,@R1
          MOV.L       L483+100,R2
          MOV.L       R14,@R2
          MOV.L       L483+104,R3
          MOV.L       R14,@R3
""")
    change("          LDS.L       @R15+,PR\n          MOV.L       @R15+,R9\n",
           "          LDS.L       @R15+,PR\n          MOV.L       @R15+,R8\n          MOV.L       @R15+,R9\n")
    return body


def kamui_driver_helpers_sections(text):
    """Retain the driver timer and hardware helpers in their US native layout."""
    def span(a,b):
        start=text.index("\n"+a+":")+1
        return text[start:text.index("\n"+b+":",start)+1]
    def change(t,old,new):
        if t.count(old)!=1:
            raise ValueError(f"Kamui driver helper inventory changed: {old}")
        return t.replace(old,new)
    padding=lambda n:"          .DATA.W     "+",".join(["H'0900"]*n)+"\n"
    timer=span("_kmiInitTimer","_kmiInitializeDriver")
    setup=span("_kmiReleaseHardware","L483")
    setup=change(setup,"          .ALIGN      32\n","")
    setup=re.sub(r"\bL483\+(\d+)",lambda m: "L483first" if int(m[1])==164 else
                 (f"L483+{int(m[1])-4}" if int(m[1])>164 else m[0]), setup)

    # Recheck the volatile timer counter at the top and after every increment.
    setup=change(setup,"""          FMOV.S      @R0,FR3
          FMUL        FR3,FR2
          FTRC        FR2,FPUL
          BRA         L479
          STS         FPUL,R4
""","""          FMOV.S      @R0,FR3
          MOV.L       @R15,R3
          FMUL        FR3,FR2
          FTRC        FR2,FPUL
          STS         FPUL,R4
          CMP/HS      R4,R3
          BT          Kwait_exit
""")
    loop=span("L480","_kmiFatalErrorEntry")
    loop=change(loop,"          MOV.L       @R15,R2\n          ADD         #1,R2\n          MOV.L       R2,@R15\n",
                "          MOV.L       @R15,R1\n          ADD         #1,R1\n          MOV.L       R1,@R15\n")
    loop=change(loop,"          RTS\n","Kwait_exit:\n          RTS\n")

    pool=span("L483","L480")
    pool=change(pool,"          .ALIGN      32\n","")
    first="          .DATA.L     H'0000006C+_kmiDeviceExtension\n"
    pool="L483first:\n"+first+change(pool,first,"")
    fatal=span("_kmiFatalErrorEntry","L484")
    fatal=change(fatal,"          .ALIGN      32\n",padding(11))
    data=text.index("          .SECTION    D,DATA,ALIGN=4\n")
    fatal_pool=text[text.index("\nL484:")+1:data]
    tail=re.sub(r"(?m)^([ \t]*)\.RES\.([BW])[ \t]+1[ \t]*$",r"\1.DATA.\2     0",text[data:])
    code=("          .SECTION    P0,CODE,ALIGN=4\n"+timer+
          "          .SECTION    P,CODE,ALIGN=4\n"+setup+loop+padding(2)+pool+
          padding(6)+fatal+fatal_pool+"          .DATA.L     "+",".join(["0"]*7)+"\n"+tail)
    used=set(re.findall(r"\b[_A-Za-z]\w*\b",re.sub(r";[^\n]*","",code)))
    defined=set(re.findall(r"(?m)^(\w+):",code))
    direct=re.findall(r"(?m)^[ \t]*\.(IMPORT|EXPORT)[ \t]+(\w+)[ \t]*$",text)
    return "".join(f"          .{op:<10} {name}\n" for op,name in direct
                   if (op=="IMPORT" and name in used) or (op=="EXPORT" and name in defined))+code


def kamui_texture_direct_variant(body):
    """Match the US direct render path using native helper calls and pools."""
    def c(old,new):
        nonlocal body
        if body.count(old)!=1:
            raise ValueError(f'Kamui direct render compiler changed: {old}')
        body=body.replace(old,new)
    pad=lambda count:"          .DATA.W     "+",".join(["H'0900"]*count)+"\n"
    c("          MOV.L       L915+52,R3 ; L486\n          JSR         @R3\n","          BSR         L486\n")
    c("          MOV.L       L915+60,R2 ; _kmiFlipVertexBuffer\n"
      "          MOV.L       L915+56,R3 ; L408\n",
      "          MOV.L       L915+52,R2 ; _kmiFlipVertexBuffer\n"
      "          MOV.L       L915+48,R3 ; L408\n")
    c("L915:",""+pad(2)+"L915:")
    c("          .DATA.L     _kmiReadRegister\n          .DATA.L     L409\n",
      "          .DATA.L     L409\n")
    c("          .DATA.L     L486\n","")
    c("          .DATA.L     _kmiFlipVertexBuffer\nL833:",
      "          .DATA.L     _kmiFlipVertexBuffer\n"+pad(4)+"L833:")
    c("          MOV.L       L916+60,R3 ; _kmiStartRenderTextureEntry\n"
      "          MOV.L       L916,R4    ; _kmiTextureRenderParam\n"
      "          JSR         @R3\n",
      "          MOV.L       L916,R4    ; _kmiTextureRenderParam\n"
      "          BSR         _kmiStartRenderTextureEntry\n")
    c("          .ALIGN      32\nL916:",pad(7)+"L916:")
    c("          .DATA.L     _kmiStartRenderTextureEntry\n",pad(2))
    c("          .ALIGN      32\nL918:",pad(1)+"L918:")
    c("          .ALIGN      32\n",pad(6))
    return body

def kamui_render_direct_sections(text):
    """Emit the two US direct rendering entries in independent native sections."""
    def span(a,b):
        start=text.index("\n"+a+":")+1
        return text[start:text.index("\n"+b+":",start)+1]
    direct=span("_kmRenderDirect","_kmRenderTexture").replace("L905","_us_kamuisurf_direct_pool")
    textured=kamui_texture_direct_variant(span("_kmRenderTextureDirect","_kmSetFramebufferTexture"))
    aliases={"L408":"SurfVertexBank","L409":"SurfRenderDirect"}
    textured=re.sub(r"\b(?:L408|L409)\b",lambda m:aliases[m[0]],textured)
    textured=re.sub(r"(?m)^([ \t]*)\.RES\.W[ \t]+1[ \t]*$",r"\1.DATA.W     0",textured)
    return ["          .SECTION    SDIR,CODE,ALIGN=4\n"+direct,
            "          .SECTION    STDIR,CODE,ALIGN=4\n          .RES.W      1\n"+textured]


def kamui_render_3v(loops):
    """Render list size/terminator loops, specialized to the US pool and frame."""
    a=loops.index("\nL824:")+1
    b=loops.index("\n          .ALIGN      32",a)+1
    body=loops[a:b]
    def replace(old,new):
        nonlocal body
        if body.count(old)!=1:
            raise ValueError(f"Kamui render list loop changed: {old!r}")
        body=body.replace(old,new)
    def asm(lines):
        return ''.join("          " + w + "\n" for w in lines.splitlines())
    def subst(old,new):
        trim=lambda s:'\n'.join(re.split(r';',v)[0].strip() for v in s.splitlines())
        a,b=trim(old),trim(new)
        # Strip SHC pool comments and normalize whitespace without affecting labels.
        nonlocal body
        if ' ; ' in body:
            body=re.sub(r'(?m)[ \t]*;[^\n]*$', '',body)
        body=re.sub(r'(?m)^([ \t]+)(\S+)[ \t]+',r'          \2 ',body)
        replace(asm(a),asm(b))
    # Delay-slot register roles changed: bit mask, outer limit, clear, inner i.
    body=re.sub(r"\bR(?:9|10|11|13)\b", lambda m:
                {"R9":"R10","R10":"R11","R11":"R13","R13":"R9"}[m[0]],body)
    names={"L824":"KR_Latency3V","L687":"KR_3V_Length",
           "L688":"KR_3V_LengthNext","L689":"KR_3V_LengthWords",
           "L690":"KR_3V_Clear","L691":"KR_3V_ClearNext",
           "L693":"KR_3V_Max","L694":"KR_3V_MaxNext",
           "L695":"KR_3V_Limit","L698":"KR_3V_Shrink",
           "L699":"KR_3V_ShrinkNext","L804":"KR_LimitError",
           "L701":"KR_RenderFinish"}
    body=re.sub(r"\bL\d+\b",lambda m:names.get(m[0],m[0]),body)
    addresses={84:84,92:88,96:96}
    body=re.sub(r"L823\+(84|92|96)\b",lambda m:"KR_ListPool+"+str(addresses[int(m[1])]),body)
    subst("""MOV.L @(R0,R14),R2
MOV.L L823+88,R0
MOV.L @R15,R3
MOV.L @R0,R1
MOV.L @R15,R0
MOV.L @(R0,R1),R1
MOV R15,R0
ADD #68,R0""","""MOV.L @R9,R1
MOV.L @(R0,R14),R2
MOV.L @(R0,R1),R1
MOV R15,R0
MOV.L @R15,R3
ADD #68,R0""")
    subst("""SHAR R1
MOV.L L823+88,R3
SHAR R1
MOV.L KR_ListPool+88,R5
SHLL2 R1
MOV.L R1,@R2
MOV #4,R6
MOV.L @R3,R2""","""SHAR R1
MOV.L KR_ListPool+88,R5
SHAR R1
SHLL2 R1
MOV.L R1,@R2
MOV #4,R6
MOV.L @R9,R2""")
    subst("""MOV.L L823+88,R2
MOV.L @R15,R0
MOV.L @R2,R3
MOV.L @(R0,R3),R1
ADD #32,R1
MOV.L R1,@(R0,R3)""","""MOV.L @R15,R0
MOV.L @R9,R3
MOV.L @(R0,R3),R2
ADD #32,R2
MOV.L R2,@(R0,R3)""")
    subst("""MOV R9,R2
MOV R5,R0
ADD #44,R2
MOV.L @(R0,R14),R3
ADD R5,R2
MOV.L @R3,R3
MOV.L @R2,R2
CMP/HI R2,R3
BF KR_3V_Limit
MOV R4,R5
SHLL2 R5
MOV R5,R0
MOV.L @(R0,R14),R2
MOV R9,R3
ADD #44,R3
MOV.L @R2,R2
ADD R5,R3
MOV.L R2,@R3""","""MOV R5,R0
MOV.L KR_ListPool+92,R2
MOV.L @(R0,R14),R3
MOV.L @(R0,R2),R2
MOV.L @R3,R3
CMP/HI R2,R3
BF KR_3V_Limit
MOV R4,R5
SHLL2 R5
MOV R5,R0
MOV.L @(R0,R14),R3
MOV.L KR_ListPool+92,R2
MOV.L @R3,R3
ADD R5,R2
MOV.L R3,@R2""")
    subst("""MOV.L R4,@(4,R15)
ADD #68,R3
ADD R3,R4
MOV.L R4,@(8,R15)""","""MOV.L R4,@(8,R15)
ADD #68,R3
ADD R3,R4
MOV.L R4,@(4,R15)""")
    subst("""MOV.L @(8,R15),R4
MOV #4,R6""","""MOV.L @(4,R15),R4
MOV #4,R6""")
    subst("""MOV.L @(4,R15),R0
MOV #32,R2""","""MOV.L @(8,R15),R0
MOV #32,R2""")
    assert "L823" not in body
    return body


def kamui_render_buffers(loops, instr, ext, pad, pool):
    """Buffered variants of the tracked Kamui render-list preparation."""
    a=loops.index("\nL702:")+1
    b=loops.index("\nL835:",a)+1
    buffered=loops[a:b]
    def replace(old,new):
        nonlocal buffered
        old=instr(old)
        new=instr(new)
        if buffered.count(old)!=1:
            raise ValueError(f"Kamui buffered render source changed: {old}")
        buffered=buffered.replace(old,new)
    buffered=re.sub(r"\bR(?:9|10|11|13)\b", lambda m:
        {"R9":"R10","R10":"R11","R11":"R13","R13":"R9"}[m[0]],buffered)
    names={"L702":"KR_Buffered","L729":"KR_BufferedLength","L730":"KR_LengthWords",
           "L731":"KR_BufferedStats","L732":"KR_BufferedNext","L733":"KR_BufferedLimit",
           "L735":"KR_BufferedReduce","L736":"KR_ClearBuffered","L737":"KR_NextReduced",
           "L804":"KR_LimitError","L835":"KR_RenderFinish","L701":"KR_RenderFinish"}
    buffered=re.sub(r"\bL\d+\b",lambda m:names.get(m[0],m[0]),buffered)
    buffered=re.sub(r"(?m)[ \t]*;[^\n]*$", '',buffered)
    buffered=re.sub(r'(?m)^[ \t]+(\S+)[ \t]+',r'          \1 ',buffered)
    buffered=re.sub(r"L834(\+\d+)?\b",lambda m:
        "KR_SharedPool"+(f"+{int(m[1][1:])-(4 if int(m[1][1:]) in (4,8,12) else 0)}" if m[1] else ""),buffered)
    replace("""MOV.L KR_SharedPool+0,R1
MOV.L @R15,R0
SHLL2 R0
MOV.L R0,@(4,R15)
MOV.L @R1,R2
MOV R15,R1
ADD #68,R1
MOV.L @(R0,R1),R1
MOV.L @(R0,R2),R2
MOV.L @R1,R1
SUB R1,R2
CMP/PZ R2
BT/S KR_LengthWords
MOV.L @(R0,R14),R3
ADD #3,R2
""","""MOV.L @R15,R0
SHLL2 R0
MOV.L R0,@(4,R15)
MOV.L @R9,R2
MOV.L @(R0,R2),R1
MOV R15,R2
ADD #68,R2
MOV.L @(R0,R2),R2
MOV.L @R2,R2
SUB R2,R1
CMP/PZ R1
BT/S KR_LengthWords
MOV.L @(R0,R14),R3
ADD #3,R1
""")
    replace("""SHAR R2
MOV.L KR_SharedPool+4,R5
SHAR R2
SHLL2 R2
MOV.L R2,@R3
MOV #4,R6
MOV.L KR_SharedPool+0,R2
MOV.L @(4,R15),R0
MOV.L @R2,R3
JSR @R12
MOV.L @(R0,R3),R4
MOV.L KR_SharedPool+0,R2
MOV.L @(4,R15),R0
MOV.L @R2,R3
MOV.L KR_SharedPool+8,R2
MOV.L @(R0,R3),R1
ADD #32,R1
MOV.L R1,@(R0,R3)
MOV R10,R0
MOV.L @R15,R3
SHAD R3,R0
MOV.L @R2,R1
TST R1,R0
BF KR_BufferedStats
MOV R3,R0
SHLL2 R0
MOV.L @(R0,R14),R1
MOV.L R13,@R1
""","""SHAR R1
MOV.L KR_SharedPool+4,R5
SHAR R1
SHLL2 R1
MOV.L R1,@R3
MOV #4,R6
MOV.L @R9,R3
MOV.L @(4,R15),R0
JSR @R12
MOV.L @(R0,R3),R4
MOV.L @(4,R15),R0
MOV R10,R1
MOV.L @R9,R3
MOV.L @(R0,R3),R2
ADD #32,R2
MOV.L R2,@(R0,R3)
MOV.L @R15,R3
MOV.L KR_SharedPool+8,R0
SHAD R3,R1
MOV.L @R0,R2
TST R2,R1
BF KR_BufferedStats
MOV R3,R0
SHLL2 R0
MOV.L @(R0,R14),R2
MOV.L R13,@R2
""")
    replace("""MOV R9,R1
MOV.L R3,@(4,R15)
MOV R3,R0
MOV.L @(4,R15),R2
ADD #44,R1
MOV.L @(R0,R14),R3
ADD R2,R1
MOV.L @R3,R3
MOV.L @R1,R2
CMP/HI R2,R3
BF KR_BufferedLimit
MOV R9,R1
MOV.L @(4,R15),R3
ADD #44,R1
MOV R3,R0
ADD R3,R1
MOV.L @(R0,R14),R3
MOV.L @R3,R2
MOV.L R2,@R1
""","""MOV R3,R0
MOV.L R3,@(4,R15)
MOV.L @(R0,R14),R3
MOV.L KR_SharedPool+12,R0
MOV.L @(4,R15),R2
MOV.L @R3,R3
MOV.L @(R0,R2),R1
CMP/HI R1,R3
BF KR_BufferedLimit
MOV.L @(4,R15),R3
MOV R3,R0
MOV.L @(R0,R14),R2
MOV.L KR_SharedPool+12,R0
MOV.L @R2,R1
MOV.L R1,@(R0,R3)
""")

    # Non-buffered draws skip the accelerator's selected list; other lists
    # record length and copy a terminator, or are cleared when not enabled.
    direct=instr("""
MOV.L KR_NoBufPool,R1
MOV.L @R1,R0
TST #32,R0
BF KR_NoBuf
BRA KR_Buffered
NOP
KR_NoBuf
MOV R15,R3
ADD #16,R3
MOV.L R13,@R15
MOV.L R3,@(4,R15)
KR_NoBufList
MOV.L KR_NoBufPool+4,R3
MOV.L @R3,R2
MOV.L @R15,R1
CMP/EQ R2,R1
BF KR_OffHardwareList
BRA KR_NoBufNext
NOP
KR_OffHardwareList
MOV.L @R15,R2
MOV R10,R1
MOV.L KR_NoBufPool+8,R3
SHAD R2,R1
MOV.L @R3,R0
TST R0,R1
BT KR_NoBufClear
SHLL2 R2
MOV.L R2,@(8,R15)
ADD R14,R2
MOV.L R2,@(12,R15)
MOV.L @R2,R1
MOV.L @(8,R15),R0
MOV.L @R9,R2
MOV.L @(8,R15),R3
MOV.L @(R0,R2),R2
MOV R15,R0
ADD #68,R0
MOV.L @(R0,R3),R3
MOV.L @R3,R0
SUB R0,R2
CMP/PZ R2
BT KR_NoBufWords
ADD #3,R2
KR_NoBufWords
SHAR R2
MOV.L KR_NoBufPool+12,R5
SHAR R2
SHLL2 R2
MOV.L R2,@R1
MOV #4,R6
MOV.L @R9,R2
MOV.L @(8,R15),R0
JSR @R12
MOV.L @(R0,R2),R4
MOV.L @(8,R15),R0
MOV.L @R9,R3
MOV.L @(R0,R3),R2
ADD #32,R2
MOV.L R2,@(R0,R3)
MOV.L @(12,R15),R3
MOV.L KR_NoBufPool+16,R0
MOV.L @(8,R15),R1
MOV.L @R3,R2
MOV.L @(R0,R1),R3
MOV.L @R2,R2
CMP/HI R3,R2
BF KR_NoBufLimit
MOV.L @R15,R4
MOV R0,R2
SHLL2 R4
MOV R4,R0
MOV.L @(R0,R14),R3
ADD R4,R2
MOV.L @R3,R3
MOV.L R3,@R2
KR_NoBufLimit
MOV.L @R15,R4
MOV.L KR_NoBufPool+20,R2
SHLL2 R4
MOV R4,R0
MOV.L @(R0,R14),R3
MOV.L @(R0,R2),R2
MOV.L @R3,R3
CMP/HI R2,R3
BF KR_NoBufNext
MOV R13,R10
KR_NoBufReduce
MOV.L KR_NoBufPool+4,R3
MOV.L @R3,R2
CMP/EQ R2,R10
BT KR_NoBufReduceClear
MOV.L KR_NoBufPool+8,R1
MOV #1,R0
SHAD R10,R0
MOV.L @R1,R2
TST R2,R0
BT KR_NoBufReduceClear
MOV.L @(4,R15),R3
MOV R10,R4
SHLL2 R4
MOV R15,R5
MOV R3,R2
MOV.L @R2,R1
MOV R10,R2
SHLL16 R2
SHLL8 R2
AND R8,R1
OR R2,R1
MOV.L R1,@R3
MOV R15,R3
MOV.L R4,@R15
ADD #68,R3
ADD R3,R4
MOV.L R4,@(8,R15)
MOV #32,R6
MOV.L @R4,R4
ADD #16,R5
JSR @R12
MOV.L @R4,R4
MOV.L @(8,R15),R4
MOV #4,R6
MOV.L KR_NoBufPool+12,R5
MOV.L @R4,R4
MOV.L @R4,R4
JSR @R12
ADD #32,R4
MOV.L @R15,R0
MOV #32,R2
MOV.L @(R0,R14),R3
MOV.L R2,@R3
BRA KR_NoBufReduced
NOP
KR_NoBufReduceClear
MOV R10,R0
SHLL2 R0
MOV.L @(R0,R14),R3
MOV.L R13,@R3
KR_NoBufReduced
ADD #1,R10
CMP/GE R11,R10
BF KR_NoBufReduce
MOV.L KR_NoBufPool+24,R3
JSR @R3
MOV #2,R4
BRA KR_CheckHardwareList
NOP
KR_NoBufClear
MOV R2,R0
SHLL2 R0
MOV.L @(R0,R14),R1
MOV.L R13,@R1
KR_NoBufNext
MOV.L @R15,R3
ADD #1,R3
CMP/GE R11,R3
BT/S KR_CheckHardwareList
MOV.L R3,@R15
BRA KR_NoBufList
NOP
KR_CheckHardwareList
MOV.L KR_NoBufPool+4,R2
MOV.L @R2,R3
MOV.L @R9,R0
SHLL2 R3
MOV.L @(R0,R3),R3
MOV R2,R0
MOV.L @R0,R1
MOV R15,R2
ADD #68,R2
SHLL2 R1
ADD R2,R1
MOV.L @R1,R1
MOV.L @R1,R1
CMP/EQ R1,R3
BT KR_EmptyHardwareList
BRA KR_RenderFinish
NOP
KR_EmptyHardwareList
MOV.L KR_NoBufPool+28,R1
MOV #16,R4
MOV.L R4,@R1
MOV.L KR_NoBufPool+32,R3
MOV.L R4,@R3
MOV R15,R4
ADD #16,R4
MOV.L @R4,R2
AND R2,R8
MOV.L KR_NoBufPool+4,R2
MOV.L @R2,R0
AND #7,R0
MOV R2,R1
SHLL16 R0
SHLL8 R0
OR R0,R8
MOV.L R8,@R4
MOV.L @R1,R14
MOV.L @R9,R0
SHLL2 R14
MOV.L KR_NoBufPool+36,R3
MOV R15,R5
MOV.L @(R0,R14),R14
ADD #16,R5
MOV.L KR_NoBufPool+40,R2
MOV #32,R6
AND R3,R14
OR R2,R14
JSR @R12
MOV R14,R4
PREF @R14
BRA KR_RenderFinish
NOP
""")+pad(8)+instr("KR_NoBufPool")+pool([
        ext(0x418),ext(0x41c),ext(0x460),"SurfListEnd","_kmiIntStatisticData+H'2C",
        ext(0x4bc),"_kmiFatalErrorEntry","H'FF000038","H'FF00003C","H'03FFFFFF","H'E0000000"
    ])+pad(10)
    return direct+buffered+instr("KR_RenderFinish")


def kamui_texture_lists(loops,instr):
    """The five list lengths, terminators and limit checks in kmRenderTexture."""
    a=loops.index("\nL743:")+1
    b=loops.index("\n          MOV.L       L836+24,R1",loops.index("BF          L743",a))+1
    body=loops[a:b]
    expected={"L743":"KR_TexList","L744":"KR_TexListWords",
              "L745":"KR_NextTexList","L746":"KR_WantsTexList"}
    body=re.sub(r"\bL\d+\b",lambda m:expected.get(m[0],m[0]),body)
    ref={20:20,24:24,28:28,32:32,36:36,40:40,44:44,48:48}
    body=re.sub(r"L836\+(\d+)\b",lambda m:"KR_TextureState+"+str(ref[int(m[1])]),body)
    return body


def kamui_texture_wait(prefix,status_slot,busy,vsync,callback,timeout,initial,instr):
    """Poll the normal render or tile busy flag until its vertical sync limit."""
    return instr(f"""
MOV.L {vsync},R3
MOV.L R12,@R3
MOV.L {busy},R{initial}
MOV.L R12,{status_slot}
MOV.L @R{initial},R{1 if initial==0 else 2}
TST R{1 if initial==0 else 2},R{1 if initial==0 else 2}
BT {prefix}_Done
{prefix}_Poll
MOV.L {callback},R3
MOV.L @R3,R2
JSR @R2
MOV.L @(4,R3),R4
MOV.L {timeout},R0
MOV.L {vsync},R3
MOV.L @R0,R1
MOV.L @R3,R2
CMP/HI R1,R2
BF {prefix}_Continue
BRA {prefix}_Done
MOV.L R13,{status_slot}
""")


def kamui_texture_wait_first(loops,instr):
    return kamui_texture_wait("KR_Tile","@R15","KR_TexturePool+36",
            "KR_TexturePool+32","KR_TexturePool+40","KR_TexturePool+44",0,instr)


def kamui_texture_prepare(loops,instr,pool,pad,ext):
    # 3V tiles can finish before we submit any lists, and the framebuffer has
    # its own ordinary busy flag, callback and timeout.
    prep=instr("""
KR_Tile_Continue
MOV.L KR_TextureState,R2
MOV.L @R2,R3
TST R3,R3
BF KR_Tile_Poll
KR_Tile_Done
MOV.L @R15,R3
TST R3,R3
BT KR_FillTextureLists
MOV.L KR_TextureState+4,R3
MOV.L R12,@R3
MOV.L KR_TextureState,R2
BRA KR_TextureNotReady
MOV.L R12,@R2
KR_FillTextureLists
MOV.L KR_TextureState+8,R4
MOV.L KR_TextureState+12,R0
MOV.L @R4,R2
MOV.L @(4,R15),R3
MOV.L @R2,R1
MOV.L R1,@(R0,R3)
MOV.L @R4,R3
MOV.L KR_TextureState+16,R0
MOV.L @(4,R3),R2
MOV.L @(4,R15),R5
MOV.L R2,@(R0,R5)
""")
    for off in (8,12,16):
        prep+=instr(f"""
MOV.L @R4,R3
ADD #16,R0
MOV.L @({off},R3),R2
MOV.L R2,@(R0,R5)
""")
    prep+=instr("MOV.L R12,@(4,R15)")+kamui_texture_lists(loops,instr)
    prep+=instr("""
MOV.L KR_TextureState+52,R1
MOV.L @R1,R2
MOV.L KR_TextureState+56,R3
MOV.L R2,@(20,R15)
MOV.L R12,@R3
MOV.L KR_TextureState+60,R0
MOV.L R12,@(8,R15)
MOV.L @R0,R2
TST R2,R2
BT KR_FrameReady
KR_FramePoll
MOV.L KR_TextureState+64,R3
MOV.L @R3,R2
JSR @R2
MOV.L @(4,R3),R4
MOV.L KR_TextureState+68,R0
MOV.L KR_TextureState+56,R3
MOV.L @R0,R1
MOV.L @R3,R2
CMP/HI R1,R2
BF KR_FrameContinue
BRA KR_FrameReady
MOV.L R13,@(8,R15)
KR_FrameContinue
MOV.L KR_TextureState+60,R2
MOV.L @R2,R3
TST R3,R3
BF KR_FramePoll
KR_FrameReady
MOV.L @(8,R15),R3
TST R3,R3
BT KR_FrameStart
MOV.L KR_TextureState,R3
MOV.L R12,@R3
KR_TextureNotReady
JSR @R10
MOV.L @R9,R4
BRA KR_TextureReturn
MOV #-1,R0
""")
    return prep+pad(4)+instr("KR_TextureState")+pool([
        ext(0x20c),ext(0x370),"_kmiVertexBuff",ext(0x378),ext(0x388),"_kmiCurrentVertexBuff",
        ext(0x33c),ext(0x41c),ext(0x460),"SurfListEnd+40","_kmiMemCopy4",
        ext(0x4bc),"_kmiFatalErrorEntry",ext(0x1b4),ext(0x368),ext(0x208),ext(0x268),ext(0x224)
    ])+pad(12)+instr("KR_FrameStart")


def kamui_texture_finish(instr,pool,pad,ext):
    """Normal TA configuration, framebuffer clipping, and final sync."""
    def reset_begin(label,off):
        return instr(f"""
MOV.L {label}+{off},R3
MOV #1,R5
JSR @R3
MOV #8,R4
MOV.L {label}+{off},R2
MOV #0,R5
JSR @R2
MOV #8,R4
""")
    def reset_end(label,off,init):
        return instr(f"""
MOV.L {label}+{off},R2
MOV.W {label}+10,R4
MOV.L {label}+{init},R5
JSR @R2
NOP
MOV.W {label}+10,R4
JSR @R8
NOP
""")
    code=instr("""
MOV.L KR_PreRenderPool+12,R2
MOV.L R13,@R2
MOV.L KR_PreRenderPool+16,R3
MOV.L R13,@R3
MOV.L @(16,R15),R1
MOV.L KR_PreRenderPool+20,R0
SHLL2 R1
SHLL2 R1
SHLL R1
MOV.L R1,@R15
MOV.L @R0,R2
TST R2,R2
BF KR_PreRender
""")+reset_begin("KR_PreRenderPool",24)
    for register,field in enumerate((12,16,24,28,20)):
        code+=instr(f"""
MOV.L KR_PreRenderPool+28,R5
MOV.L @R15,R3
MOV.W KR_PreRenderPool+{register*2},R4
ADD R3,R5
MOV.L KR_PreRenderPool+24,R3
JSR @R3
MOV.L @({field},R5),R5
""")
    code+=reset_end("KR_PreRenderPool",24,32)+instr("KR_PreRender")
    code+=kamui_texture_wait("KR_Render","@(16,R15)","KR_PreRenderPool+40",
                            "KR_PreRenderPool+36","KR_PreRenderPool+44",
                            "KR_PreRenderPool+48",1,instr)
    code+=instr("""
KR_Render_Continue
MOV.L KR_PreRenderPool+40,R2
MOV.L @R2,R3
TST R3,R3
BF KR_Render_Poll
KR_Render_Done
MOV.L @(16,R15),R3
TST R3,R3
BT KR_SubmitRender
MOV.L KR_PreRenderPool+12,R3
MOV.L R12,@R3
JSR @R10
MOV.L @R9,R4
BRA KR_TextureReturn
MOV #-2,R0
KR_PreRenderPool
.DATA.W H'0124,H'012C,H'0128,H'0130,H'0164,H'0144
""")+pool([ext(0x370),ext(0x20c),ext(0x33c),"_kmiWriteRegister",ext(0x464),
            "H'80000000",ext(0x368),ext(0x208),ext(0x268),ext(0x224)])+pad(6)
    # Existing standard render queue handoff, no DMA implementation changes.
    code+=instr("""
KR_SubmitRender
MOV.L KR_RenderPool+4,R2
MOV.L R14,@R2
MOV.L KR_RenderPool+8,R1
MOV.L @R1,R3
MOV.L KR_RenderPool+12,R0
MOV.L R3,@R0
ADD #8,R2
MOV.L R12,@R2
MOV.L KR_RenderPool+16,R1
MOV.L @R1,R3
TST R3,R3
BF KR_FinalizeHardwareList
MOV.W KR_RenderPool,R4
BRA KR_RenderLists
NOP
KR_FinalizeHardwareList
MOV.L KR_RenderPool+20,R0
MOV #16,R3
MOV.L R3,@R0
MOV R3,R2
MOV.L KR_RenderPool+24,R3
MOV.L R2,@R3
MOV.L KR_RenderPool+28,R1
MOV.L @R1,R14
MOV.L KR_RenderPool+32,R2
SHLL2 R14
MOV.L KR_RenderPool+36,R3
MOV #4,R6
MOV.L @R2,R0
MOV.L KR_RenderPool+40,R2
MOV.L @(R0,R14),R14
MOV.L KR_RenderPool+44,R5
AND R3,R14
MOV.L KR_RenderPool+48,R3
OR R2,R14
JSR @R3
MOV R14,R4
PREF @R14
MOV.L KR_RenderPool+28,R2
MOV.L @R2,R4
KR_RenderLists
MOV.L KR_RenderPool+52,R3
JSR @R3
NOP
MOV.L KR_RenderPool+56,R3
MOV.L @R3,R1
MOV.L R1,@(8,R15)
MOV.L KR_RenderPool+60,R1
MOV.L @R1,R2
MOV.L KR_RenderPool+64,R0
MOV.L R2,@(16,R15)
MOV.L @(16,R11),R7
MOV.L R7,@(12,R15)
MOV.L @R0,R2
CMP/HI R2,R7
BF/S KR_ClampYSurface
MOV.L @(12,R11),R6
MOV.L KR_RenderPool+64,R3
MOV.L @R3,R7
BRA KR_ClampX
NOP
KR_ClampYSurface
MOV.L @(12,R15),R7
KR_ClampX
MOV.L KR_RenderPool+68,R2
MOV.L R6,@(4,R15)
MOV.L @R2,R3
CMP/HI R3,R6
BF/S KR_ClampXSurface
MOV #0,R5
MOV.L KR_RenderPool+68,R1
BRA KR_ApplyTextureClip
MOV.L @R1,R6
""")+pad(11)+instr("""
KR_RenderPool
.DATA.W H'00FF,0
""")+pool([
        ext(0x35c),ext(0x460),ext(0x360),ext(0x33c),"H'FF000038","H'FF00003C",
        ext(0x41c),"_kmiCurrentVertexBuff","H'03FFFFFF","H'E0000000",
        "SurfListEnd+40","_kmiMemCopy4","_kmiReqRestOfDMA",ext(0x2ac),
        ext(0x2b0),ext(0x4c),ext(0x48)
    ])+pad(12)+instr("""
KR_ClampXSurface
MOV.L @(4,R15),R6
KR_ApplyTextureClip
MOV.L KR_FinishPool,R2
JSR @R2
MOV R5,R4
MOV.L KR_FinishPool+4,R2
MOV.L @R2,R3
MOV.L KR_FinishPool+8,R1
MOV.L R3,@R1
MOV.L KR_FinishPool+12,R3
MOV.L @R3,R0
MOV.L KR_FinishPool+16,R2
MOV.L R0,@R2
MOV.L KR_FinishPool+4,R0
MOV.L @(8,R15),R1
MOV.L R1,@R0
MOV.L KR_FinishPool+12,R1
MOV.L @(16,R15),R3
MOV.L R3,@R1
MOV.L KR_FinishPool+20,R4
BSR _kmiStartRenderTextureEntry
NOP
MOV.L KR_FinishPool+24,R3
MOV.L @(20,R15),R2
MOV.L R2,@R3
JSR @R10
MOV.L @R9,R4
MOV.L KR_FinishPool+28,R2
MOV.L @R2,R0
CMP/EQ #1,R0
BT KR_FinalVSync
BRA KR_TextureSuccess
NOP
KR_FinalVSync
MOV.L KR_FinishPool+32,R1
MOV.L R12,@R1
MOV.L KR_FinishPool+36,R0
MOV.L @R0,R3
TST R3,R3
BT/S KR_FinalReady
MOV R12,R14
KR_FinalPoll
MOV.L KR_FinishPool+40,R3
MOV.L @R3,R2
JSR @R2
MOV.L @(4,R3),R4
MOV.L KR_FinishPool+44,R0
MOV.L KR_FinishPool+32,R3
MOV.L @R0,R1
MOV.L @R3,R2
CMP/HI R1,R2
BF KR_FinalContinue
BRA KR_FinalReady
MOV R13,R14
KR_FinalContinue
MOV.L KR_FinishPool+36,R2
MOV.L @R2,R3
TST R3,R3
BF KR_FinalPoll
KR_FinalReady
TST R14,R14
BT KR_FinalReset
MOV.L KR_FinishPool+48,R2
MOV.L R12,@R2
BRA KR_TextureReturn
MOV #-3,R0
""")+pad(3)+instr("KR_FinishPool")+pool([
        "_kmSetPixelClipping",ext(0x2ac),"_kmiTextureRenderParam+12",ext(0x2b0),
        "_kmiTextureRenderParam+16","_kmiTextureRenderParam",ext(0x1b4),
        ext(0x33c),ext(0x368),ext(0x208),ext(0x268),ext(0x224),ext(0x370)
    ])+pad(6)+instr("KR_FinalReset")+reset_begin("KR_TextureEndPool",12)
    code+=instr("""
MOV.L KR_TextureEndPool+16,R5
MOV.L @R15,R3
MOV.W KR_TextureEndPool,R4
ADD R3,R5
MOV.L KR_TextureEndPool+12,R3
JSR @R3
MOV.L @(12,R5),R5
MOV.W KR_TextureEndPool+2,R4
MOV.L KR_TextureEndPool+12,R3
MOV.L @R15,R14
MOV.L KR_TextureEndPool+20,R0
JSR @R3
MOV.L @(R0,R14),R5
""")
    for register,bank in ((4,24),(6,28)):
        code+=instr(f"""
MOV.L KR_TextureEndPool+12,R3
MOV.W KR_TextureEndPool+{register},R4
MOV.L KR_TextureEndPool+{bank},R0
JSR @R3
MOV.L @(R0,R14),R5
""")
    code+=instr("""
MOV.L KR_TextureEndPool+12,R3
MOV.W KR_TextureEndPool+8,R4
MOV.L KR_TextureEndPool+32,R0
JSR @R3
MOV.L @(R0,R14),R5
""")+reset_end("KR_TextureEndPool",12,36)+instr("KR_TextureSuccess")
    return code


def kamui_render_ordinary_sections(text, loops):
    """Lower the US layouts of the render entry setup and shared return path.

    The list pointers and sizes are the same STARTS/SIZES fields as in the
    tracked Kamui surface source; the US entry schedules their loads differently.
    The render-to-texture entry keeps its narrower slot cursors, tests the
    surface flag before choosing the stride, and uses the native shared pool.
    """
    def instr(s):
        return ''.join(v+':\n' if v.startswith('KR_') and ' ' not in v else
                       '          '+v+'\n' for v in s.strip().splitlines())
    def pad(n):
        return "          .DATA.W " + ",".join(["H'0900"]*n) + "\n" if n else ""
    def hole(n):
        return f"          .RES.B {n}\n"
    def pool(words):
        return ''.join("          .DATA.L "+v+"\n" for v in words)
    def ext(n):
        return f"H'{n:08X}+_kmiDeviceExtension"

    start=text.index("\n_kmRender:")+1
    end=text.index("\nL686:",start)
    prefix=text[start:end+1]
    # Same copy of the eight-word empty list header, two loads per copy pair.
    old=re.search(r"(?ms)^          MOV.L +@R3,R1\n.*?^          MOV.L +R1,@\(28,R2\)\n",prefix)
    if not old or "BSR         _kmiSetOpaqueDummy" not in prefix:
        raise ValueError("Kamui render prologue changed")
    header=instr("""
MOV.L @R3,R1
MOV.L @(4,R3),R0
MOV.L R1,@R2
MOV.L R0,@(4,R2)
""")
    for q in (8,16,24):
        header+=instr(f"""
MOV.L @({q+4},R3),R0
MOV.L @({q},R3),R1
MOV.L R1,@({q},R2)
MOV.L R0,@({q+4},R2)
""")
    prefix=prefix[:old.start()]+header+prefix[old.end():]
    prefix=re.sub(r"\bL884\b","KR_ListPool",prefix)
    prefix=re.sub(r"\bL686\b","KR_StartLists",prefix)

    # Frame layout (start pointer offsets 68..84, size pointers 48..64).
    entries=instr("""
KR_StartLists
MOV.L KR_ListPool+20,R1
MOV.L @R1,R13
MOV.L KR_ListPool+24,R2
SHLL2 R13
MOV R15,R3
ADD #68,R3
ADD R13,R2
MOV.L R3,@(4,R15)
MOV.L R2,@R3
MOV R15,R5
MOV.L KR_ListPool+32,R2
ADD #76,R5
MOV.L KR_ListPool+28,R3
MOV R15,R6
ADD R13,R2
MOV R15,R7
ADD #72,R6
MOV R15,R14
ADD R13,R3
MOV.L R3,@R6
MOV R15,R3
MOV.L R2,@R5
ADD #80,R3
MOV.L KR_ListPool+36,R2
ADD #84,R7
MOV.L R3,@R15
ADD #48,R14
ADD R13,R2
MOV.L R2,@R3
MOV.L KR_ListPool+40,R3
MOV.L KR_ListPool+44,R2
ADD R13,R3
ADD R13,R2
MOV.L R3,@R7
MOV.L KR_ListPool+48,R3
MOV.L KR_ListPool+64,R4
ADD R13,R3
MOV.L R2,@R14
MOV.L R3,@(4,R14)
MOV.L KR_ListPool+56,R3
MOV.L KR_ListPool+52,R2
ADD R13,R3
ADD R13,R2
MOV.L R2,@(8,R14)
MOV.L R3,@(12,R14)
MOV.L KR_ListPool+60,R2
ADD R2,R13
MOV.L R13,@(16,R14)
MOV.L @R4,R0
MOV.L @(4,R15),R3
MOV.L @R0,R0
MOV.L @R3,R3
MOV.L R0,@R3
MOV.L @R4,R0
MOV.L @R6,R3
MOV.L @(4,R0),R0
MOV.L R0,@R3
MOV.L @R4,R0
MOV.L @R5,R3
MOV.L @(8,R0),R0
MOV.L R0,@R3
MOV.L @R15,R3
MOV.L @R4,R0
MOV.L @R3,R3
MOV.L @(12,R0),R0
MOV.L R0,@R3
MOV.L @R4,R0
MOV #1,R10
MOV.L @R7,R3
MOV #5,R11
MOV.L @(16,R0),R0
MOV.L KR_ListPool+76,R12
MOV.L R0,@R3
MOV.L KR_ListPool+80,R0
MOV.L KR_ListPool+72,R9
MOV.L KR_ListPool+68,R8
MOV.L @R0,R3
TST R3,R3
BT/S KR_Latency3V
MOV #0,R13
BRA KR_BufferMode
NOP
KR_Latency3V
""")
    pools=pad(1)+instr("KR_ListPool")+pool([
        "SurfListEnd+8",*(ext(n) for n in
                         (0x08,0x4A8,0x4B0,0x1C4,0x354,0x378,0x388,0x398,
                          0x3A8,0x3B8,0x3C8,0x3D8,0x3E8,0x3F8,0x408)),
        "_kmiVertexBuff","H'F0FFFFFF","_kmiCurrentVertexBuff","_kmiMemCopy4",
        ext(0x33c),ext(0x460),"SurfListEnd","_kmiIntStatisticData+H'2C",ext(0x4bc)
    ])+pad(14)+instr("KR_BufferMode")+kamui_render_buffers(loops,instr,ext,pad,pool)
    render_tail=instr("""
MOV.L KR_SharedPool+28,R14
MOV.L KR_SharedPool+24,R2
MOV.L KR_SharedPool+32,R3
MOV.L R13,@R2
MOV.L @R14,R0
ADD #1,R0
AND #1,R0
MOV.L R0,@R14
JSR @R3
MOV R0,R4
MOV #0,R0
ADD #88,R15
LDS.L @R15+,PR
MOV.L @R15+,R8
MOV.L @R15+,R9
MOV.L @R15+,R10
MOV.L @R15+,R11
MOV.L @R15+,R12
MOV.L @R15+,R13
RTS
MOV.L @R15+,R14
""")

    a=text.index("\n_kmRenderDirect:")+1
    b=text.index("\n_kmRenderTexture:",a)+1
    direct=text[a:b].replace("L905","KR_SharedPool+12")
    # Parenthesize the original pool's addend as one displacement.
    direct=re.sub(r"KR_SharedPool\+12\+(\d+)",lambda x:
                  "KR_SharedPool+"+str(12+int(x[1])),direct)
    a=b
    b=text.index("\n          .ALIGN      32",a)+1
    texture=text[a:b]
    texture=texture.replace("R4,R12","R4,R11")
    texture=texture.replace("L905+16,R11; L408","KR_SharedPool+28,R9")
    texture=texture.replace("L905+20,R10; _kmiFlipVertexBuffer","KR_SharedPool+32,R10")
    lines=texture.splitlines(keepends=True)
    at=next(i for i,l in enumerate(lines) if "KR_SharedPool+28,R9" in l)
    if not "MOV         R0,R14" in lines[at+1] or not "KR_SharedPool+32,R10" in lines[at+2]:
        raise ValueError("Kamui texture prologue changed")
    lines[at],lines[at+2]=lines[at+2],lines[at]
    texture=''.join(lines).replace("@R11,R4","@R9,R4").replace(
        "L778","KR_TextureBegin").replace("L779","KR_TextureReturn")
    texture+=pad(3)+instr("KR_SharedPool")+pool([
        "_kmQueryFinishFlushVertexBuffer","SurfListEnd",ext(0x460),
        "_kmiIntStatisticData+H'2C",ext(0x4bc),"_kmiFatalErrorEntry",
        "SurfRenderDirect","SurfVertexBank","_kmiFlipVertexBuffer",
        ext(0x36c),ext(0x374)
    ])+pad(10)
    texture+=instr("""
KR_TextureBegin
MOV.L @(24,R11),R0
MOV.L KR_TexturePool+4,R8
TST #16,R0
BT KR_SurfaceWidth
MOV.W KR_TexturePool,R4
JSR @R8
NOP
AND #31,R0
MOV.L KR_TexturePool+8,R3
SHLL2 R0
SHLL2 R0
SHLL R0
SHLL2 R0
SHLL2 R0
SHLR2 R0
SHLR2 R0
SHLR2 R0
BRA KR_TextureAddress
MOV.L R0,@R3
KR_SurfaceWidth
MOV.L @(12,R11),R1
MOV.L KR_TexturePool+8,R2
SHLL2 R1
SHLL2 R1
SHLR2 R1
SHLR2 R1
SHLR2 R1
MOV.L R1,@R2
KR_TextureAddress
MOV.L @(28,R11),R0
MOV.L KR_TexturePool+12,R3
MOV.L KR_TexturePool+16,R2
MOV.L KR_TexturePool+20,R1
OR R3,R0
MOV.L R0,@R2
MOV.L @R1,R14
MOV R14,R2
MOV R14,R3
MOV #1,R13
MOV.L KR_TexturePool+24,R0
SHLL2 R2
AND R13,R3
ADD #36,R1
MOV.L R3,@(16,R15)
MOV.L R2,@(4,R15)
ADD R1,R2
MOV.L R2,@(12,R15)
MOV.L @(4,R15),R3
MOV.L KR_TexturePool+28,R2
ADD R3,R0
MOV.L R0,@(8,R15)
MOV.L @R2,R1
TST R1,R1
BF/S KR_FillTextureLists
MOV #0,R12
""")+kamui_texture_wait_first(loops,instr)+pad(8)+instr("""
KR_TexturePool
.DATA.W H'00E4,0
""")+pool([
        "_kmiReadRegister","_kmiTextureRenderParam+4","H'01000000",
        "_kmiTextureRenderParam+8",*(ext(n) for n in
                        (0x354,0x3C8,0x33c,0x368,0x20C,0x268,0x228))
    ])+pad(8)+kamui_texture_prepare(loops,instr,pool,pad,ext)
    texture+=kamui_texture_finish(instr,pool,pad,ext)+instr("""
MOV.L KR_TextureEndPool+40,R3
MOV.L KR_TextureEndPool+44,R2
MOV.L R12,@R3
MOV.L R15,@R2
MOV #0,R0
KR_TextureReturn
ADD #56,R15
LDS.L @R15+,PR
MOV.L @R15+,R8
MOV.L @R15+,R9
MOV.L @R15+,R10
MOV.L @R15+,R11
MOV.L @R15+,R12
MOV.L @R15+,R13
RTS
""")
    # The old direct texture entry starts immediately after the return slot.
    texture+=instr("MOV.L @R15+,R14")
    old_textured=kamui_render_direct_sections(text)[1].splitlines(keepends=True)[2:]
    old_textured=''.join(old_textured).replace("\nL915:","\nKR_TextureEndPool:\nL915:")
    return "          .SECTION    SRO,CODE,ALIGN=32\n"+prefix+entries+kamui_render_3v(loops).split("KR_Latency3V:",1)[1]+pools+render_tail+direct+texture+old_textured


def sprite_us_billboard_aspect(data):
    """US scales each billboard edge by screen aspect before translation."""
    text=data.decode("latin-1")
    new="\r\n" if "\r\n" in text else "\n"
    anchor=new.join((
        "        FMOV.S      @R15+,FR3",
        "        FMOV.S      @R15+,FR7",
        "        FADD        FR3,FR0",
        "        FADD        FR7,FR1",
        "        FADD        FR3,FR4",
        "        FADD        FR7,FR5",
        "        FADD        FR3,FR8",
        "        FADD        FR7,FR9",
        "        FADD        FR3,FR12",
        "        FADD        FR7,FR13",
    ))
    a=text.index("\n_sprite_emit_billboard:")
    b=text.index("\n_sprite_emit_transformed:",a)
    before,body,after=text[:a],text[a:b],text[b:]
    if body.count(anchor)!=1:
        raise ValueError("Kamui sprite billboard translation sequence changed")
    head,*ops=anchor.split(new)[1:]
    scaled=[anchor.split(new)[0],head,
            "        MOV.L       #__nj_scr_aspect_x_,R0",
            "        FMOV.S      @R0,FR6",
            "        MOV.L       #__nj_scr_aspect_y_,R1",
            "        FMOV.S      @R1,FR10"]
    for k,op in enumerate(ops):
        reg=op.split(",")[1]
        scaled+=["        FMUL        "+("FR6," if k%2==0 else "FR10,")+reg,op]
    return (before+body.replace(anchor,new.join(scaled),1)+after).encode("latin-1")


def native_rgb_helpers(text):
    """Keep the R10 light calculators; schedule US color and fade helpers."""
    def asm(s):
        ls=[]
        for t in s.strip().splitlines():
            if not t or t.startswith(';') or t.endswith(':'):
                ls.append(t)
            else:
                op,arg=t.split(' ',1) if ' ' in t else (t,'')
                if op=='FMOV' and '@' in arg:op='FMOV.S'
                ls.append(('          '+op.ljust(12)+arg).rstrip())
        return '\n'.join(ls)+'\n'
    def reverse(nrm,frame,label):
        # The normal lives in the shared light context; reverse into frame.
        return asm(f"""
MOV.L @{nrm},R3
MOV #{frame},R0
FMOV @R3,FR3
FNEG FR3
FMOV FR3,@(R0,R15)
MOV #4,R0
MOV.L @{nrm},R3
FMOV @(R0,R3),FR3
MOV #{frame+4},R0
FNEG FR3
FMOV FR3,@(R0,R15)
MOV #8,R0
MOV.L @{nrm},R3
FMOV @(R0,R3),FR3
MOV R15,R3
ADD #{frame},R3
FNEG FR3
MOV #{frame+8},R0
FMOV FR3,@(R0,R15)
MOV.L R3,@{nrm}
{label}:
""")
    def accumulate(pool,call,mat,point=None):
        # Run queued color calculators, add diffuse alpha, then depth fade.
        s=asm(f"""
MOV.L {pool}+{call},R2
JSR @R2
NOP
MOV.L {pool}+{mat},R3
MOV.L @R14,R1
FMOV @R3,FR3
FMOV @R1,FR2
FADD FR3,FR2
FMOV FR2,@R1
""")
        if point:s+=asm(f"BSR L838\nMOV.L {point},R4")
        return s
    s=asm("""
L838:
; Optional fade of the shared diffuse alpha.
MOV.L RGBPool,R2
MOV.L @R2,R3
TST R3,R3
BT RGBFadeDone
MOV.L RGBPool+4,R3
MOV #8,R0
MOV.L RGBPool+8,R1
MOV.L @R3,R4
FMOV @R1,FR4
FMOV @(R0,R4),FR3
FCMP/GT FR4,FR3
BF RGBFadeDone
MOV.L RGBPool+16,R3
FMOV @(R0,R4),FR2
FMOV @R3,FR3
MOV.L RGBPool+12,R2
FCMP/GT FR2,FR3
BF/S RGBFadeZero
MOV.L @R2,R5
FMOV @(R0,R4),FR3
MOV.L RGBPool+20,R1
FSUB FR4,FR3
FLDI1 FR1
FMOV @R1,FR2
FMUL FR2,FR3
FNEG FR3
FMOV FR3,FR4
FADD FR1,FR4
FMOV @R5,FR3
BRA RGBFadeWrite
FMUL FR4,FR3
RGBFadeZero:
FLDI0 FR3
RGBFadeWrite:
FMOV FR3,@R5
RGBFadeDone:
RTS
NOP
_njCalculateLightsRGB:
MOV.L R14,@-R15
MOV.L R13,@-R15
MOV.L R8,@-R15
FMOV FR15,@-R15
STS.L PR,@-R15
ADD #-12,R15
MOV.L RGBPool+4,R3
MOV #12,R8
MOV.L RGBPool+12,R14
MOV R4,R0
FLDI0 FR15
MOV R4,R1
MOV R4,R2
MOV.L RGBPool+24,R13
TST R7,R7
MOV.L R6,@R13
MOV.L R5,@R3
MOV R4,R3
ADD R3,R8
MOV.L R4,@R14
MOV #8,R3
FMOV FR15,@R8
FMOV FR15,@(R0,R3)
MOV #4,R0
FMOV FR15,@(R0,R1)
MOV #12,R0
FMOV FR15,@R2
MOV.L @R14,R4
ADD #16,R4
FMOV FR15,@(R0,R4)
MOV R3,R0
FMOV FR15,@(R0,R4)
MOV #4,R0
BT/S RGBApplyLights
FMOV FR15,@(R0,R4)
MOV.L @R13,R2
MOV #4,R0
FMOV @R2,FR3
FNEG FR3
FMOV FR3,@R15
MOV.L @R13,R3
FMOV @(R0,R3),FR3
MOV #4,R0
FNEG FR3
FMOV FR3,@(R0,R15)
MOV #8,R0
MOV.L @R13,R3
FMOV @(R0,R3),FR3
MOV R15,R3
MOV #8,R0
FNEG FR3
FMOV FR3,@(R0,R15)
MOV.L R3,@R13
RGBApplyLights:
""")+accumulate("RGBPool",28,32)+asm("""
; The float RGB entry inlines the same fade calculation into its output.
MOV.L RGBPool,R1
MOV.L @R1,R2
TST R2,R2
BT RGBDone
MOV.L RGBPool+4,R2
MOV #8,R0
MOV.L RGBPool+8,R3
MOV.L @R2,R4
FMOV @R3,FR4
FMOV @(R0,R4),FR3
FCMP/GT FR4,FR3
BF RGBDone
MOV.L RGBPool+16,R1
FMOV @(R0,R4),FR2
FMOV @R1,FR3
FCMP/GT FR2,FR3
BF/S RGBZero
MOV.L @R14,R5
FMOV @(R0,R4),FR3
MOV.L RGBPool+20,R3
FSUB FR4,FR3
FLDI1 FR1
FMOV @R3,FR2
FMUL FR2,FR3
FNEG FR3
FMOV FR3,FR4
FADD FR1,FR4
FMOV @R5,FR3
FMUL FR4,FR3
BRA RGBDone
FMOV FR3,@R5
RGBZero:
FMOV FR15,@R5
RGBDone:
ADD #12,R15
LDS.L @R15+,PR
FMOV @R15+,FR15
MOV.L @R15+,R8
MOV.L @R15+,R13
RTS
MOV.L @R15+,R14
_njCalculateLightsRGBVertex:
MOV.L R14,@-R15
MOV.L R13,@-R15
MOV.L R12,@-R15
STS.L PR,@-R15
ADD #-52,R15
MOV.L RGBPool+4,R2
MOV R4,R13
MOV.L RGBPool+12,R14
MOV.L RGBPool+24,R12
MOV.L RGBPool+36,R1
MOV.L R5,@R15
MOV.L R7,@(4,R15)
MOV.L R6,@R12
MOV.L @R15,R3
MOV.L R3,@R2
MOV R15,R3
ADD #8,R3
MOV.L R3,@R14
JSR @R1
MOV R3,R4
MOV.L RGBPool+36,R3
MOV.L @R14,R4
JSR @R3
ADD #16,R4
MOV.L @(4,R15),R2
TST R2,R2
BT RGBVertexApply
""")+reverse("R12",40,"RGBVertexApply")+accumulate("RGBPool",28,32,"@R15")+asm("""
; Multiply diffuse RGBA and specular RGB by the generated lighting.
MOV.L @R14,R3
MOV #4,R0
FMOV @R13,FR2
MOV R0,R1
FMOV @R3,FR3
MOV R13,R4
ADD #16,R4
FMUL FR3,FR2
FMOV FR2,@R13
MOV.L @R14,R3
FMOV @(R0,R13),FR2
ADD R3,R1
FMOV @R1,FR3
FMUL FR3,FR2
FMOV FR2,@(R0,R13)
""")
    for off,ptr in ((8,"R13"),(12,"R13"),(4,"R4"),(8,"R4"),(12,"R4")):
        s+=asm(f"""
MOV #{off},R0
MOV.L @R14,R3
MOV R0,R1
FMOV @(R0,{ptr}),FR2
""")
        if ptr=="R4":s+=asm("ADD #16,R3")
        s+=asm(f"""
ADD R3,R1
FMOV @R1,FR3
FMUL FR3,FR2
FMOV FR2,@(R0,{ptr})
""")
    s+=asm("""
ADD #52,R15
LDS.L @R15+,PR
MOV.L @R15+,R12
MOV.L @R15+,R13
RTS
MOV.L @R15+,R14
RGBPool:
.DATA.L __nj_depth_enable_,__nj_ptr_rgb_lt_pnt_,__nj_depth_near_,__nj_ptr_rgb_lt_argb_
.DATA.L __nj_depth_far_,__nj_depth_range_,__nj_ptr_rgb_lt_nml_,L835
.DATA.L __nj_light_material_+16,L832
_njCalculateLightsRGBPacked:
MOV.L R14,@-R15
MOV.L R13,@-R15
STS.L PR,@-R15
ADD #-56,R15
MOV.L RGBPackedPool+4,R2
MOV.L RGBPackedPool+8,R14
MOV.L RGBPackedPool,R13
MOV.L RGBPackedPool+12,R1
MOV.L R4,@R15
MOV.L R5,@(4,R15)
MOV.L R7,@(8,R15)
MOV.L R6,@R13
MOV.L @(4,R15),R3
MOV.L R3,@R2
MOV R15,R3
ADD #12,R3
MOV.L R3,@R14
JSR @R1
MOV R3,R4
MOV.L RGBPackedPool+12,R3
MOV.L @R14,R4
JSR @R3
ADD #16,R4
MOV.L @(8,R15),R2
TST R2,R2
BT RGBPackedApply
""")+reverse("R13",44,"RGBPackedApply")+accumulate("RGBPackedPool",16,20,"@(4,R15)")+asm("""
; Convert to unsigned channels in hardware order and saturate at 255.
MOV.L @R14,R7
MOVA RGBPackedPool+24,R0
FMOV @R0,FR4
MOV #4,R0
FMOV @R7,FR3
MOV.L @R14,R1
FMUL FR4,FR3
MOV.L @R14,R13
MOV.L @R14,R6
MOV.W RGBPackedLimit,R4
FTRC FR3,FPUL
FMOV @(R0,R1),FR3
MOV #8,R0
FMUL FR4,FR3
STS FPUL,R7
FTRC FR3,FPUL
FMOV @(R0,R13),FR3
MOV #12,R0
CMP/HI R4,R7
FMUL FR4,FR3
STS FPUL,R1
FTRC FR3,FPUL
FMOV @(R0,R6),FR3
FMUL FR4,FR3
STS FPUL,R13
FTRC FR3,FPUL
BF/S RGBPackedA
STS FPUL,R6
MOV R4,R7
RGBPackedA:
CMP/HI R4,R1
BF/S RGBPackedR
MOV #0,R5
MOV R4,R1
RGBPackedR:
CMP/HI R4,R13
BF RGBPackedG
MOV R4,R13
RGBPackedG:
CMP/HI R4,R6
BF RGBPackedB
MOV R4,R6
RGBPackedB:
SHLL16 R7
MOV.L @R15,R3
SHLL16 R1
SHLL8 R7
SHLL8 R13
OR R1,R7
OR R13,R7
MOV #4,R0
OR R6,R7
MOV.L R7,@R3
MOV.L @R14,R13
ADD #16,R13
FMOV @(R0,R13),FR3
MOV #8,R0
FMUL FR4,FR3
FTRC FR3,FPUL
FMOV @(R0,R13),FR3
MOV #12,R0
FMUL FR4,FR3
STS FPUL,R6
FTRC FR3,FPUL
FMOV @(R0,R13),FR3
CMP/HI R4,R6
FMUL FR4,FR3
STS FPUL,R7
FTRC FR3,FPUL
BF/S RGBSpecR
STS FPUL,R14
MOV R4,R6
RGBSpecR:
CMP/HI R4,R7
BF RGBSpecG
MOV R4,R7
RGBSpecG:
CMP/HI R4,R14
BF RGBSpecB
MOV R4,R14
RGBSpecB:
SHLL8 R7
MOV.L RGBPackedPool+28,R2
SHLL16 R6
MOV.L @R15,R3
OR R7,R6
OR R14,R6
OR R2,R6
MOV.L R6,@(4,R3)
ADD #56,R15
LDS.L @R15+,PR
MOV.L @R15+,R13
RTS
MOV.L @R15+,R14
RGBPackedLimit:
.DATA.W 255,0
RGBPackedPool:
.DATA.L __nj_ptr_rgb_lt_nml_,__nj_ptr_rgb_lt_pnt_,__nj_ptr_rgb_lt_argb_
.DATA.L L832,L835,__nj_light_material_+16
.FDATA.S F'255.0
.DATA.L H'FF000000
""")
    a=text.index("\nL838:")+1
    b=text.index("          .SECTION    DSG,",a)
    old=text[a:b]
    if any(old.count(k+":")!=1 for k in ("L838","_njCalculateLightsRGB",
              "_njCalculateLightsRGBVertex","_njCalculateLightsRGBPacked")):
        raise ValueError("Ninja lighting compiler entries changed")
    return text[:a]+s+text[b:]


def clip_sections(text, imports):
    """Isolate four native texture clippers, preserving symbolic relocations."""
    a=text.index('L998:'); z=text.index('L1092:',a)
    body=text[a:z]
    parts=[]
    names=('L998','L1026','L1053','L1071','L1092')
    decls={}
    for f,succ,frm,entry,tmp in zip(names,names[1:],(36,40,20,16),('#24,R14','#28,R14','#8,R12','#4,R14'),(20,24,None,None)):
        l=body.index(f+':')
        r=body.index(succ+':') if succ in body else len(body)
        part=body[l:r]
        line=lambda v:'          '+v.split()[0].ljust(12)+' '.join(v.split()[1:])
        def sub(old,new):
            nonlocal part
            a='\n'.join(map(line,old.split(';')))
            b='\n'.join(map(line,new.split(';')))
            if part.count(a)!=1:raise ValueError(f'{f}: shape changed: {old} ({part.count(a)})')
            part=part.replace(a,b)
        sub(f'ADD #-{frm},R15',f'ADD #-{frm+8},R15')
        sub(f'ADD #{frm},R15',f'ADD #{frm+8},R15')
        n,r=entry.split(',')
        sub('ADD '+entry,f'ADD #{int(n[1:])+8},{r}')
        if tmp is not None:
            sub(f'MOV.L R0,@({tmp},R15)',f'MOV.L R0,@({tmp+8},R15)')
            sub(f'MOV.L @({tmp},R15),R7',f'MOV.L @({tmp+8},R15),R7')
        # The US allocator keeps two copies of the previous corner pointer,
        # one per interpolated coordinate, before overwriting its register.
        prev={'L998':'@R13,R1','L1026':'@R10,R2','L1053':'@R11,R3','L1071':'@R11,R1'}[f]
        reg=prev.split(',')[-1]
        first,last={'L998':(24,20),'L1026':(28,24),'L1053':(12,8),'L1071':(8,4)}[f]
        sub(f'MOV #32,R0;MOV.L {prev};FMOV.S @(R0,{reg}),FR5',
            f'MOV #32,R0;MOV.L {prev};MOV.L {reg},@({first},R15);FMOV.S @(R0,{reg}),FR5')
        if f=='L1053':
            sub(f'MOV #16,R0;FMOV.S FR2,@(R0,R6);MOV #36,R0;MOV.L {prev};ADD #1,R7',
                f'MOV #16,R0;ADD #1,R7;FMOV.S FR2,@(R0,R6);MOV #36,R0;MOV.L {prev};MOV.L {reg},@({last},R15)')
        else:
            sub(f'MOV #36,R0;MOV.L {prev};FMOV.S @(R0,{reg}),FR5' if f!='L1071' else f'MOV #36,R0;MOV.L {prev};FMOV.S @(R0,{reg}),FR5',
                f'MOV #36,R0;MOV.L {prev};MOV.L {reg},@({last},R15);FMOV.S @(R0,{reg}),FR5')
        # Reorder independent fetches, moves and loop accounting without
        # changing the floating-point arithmetic or its rounding order.
        if f=='L998':
            sub('ADD R11,R13;ADD R11,R10;FMOV.S @R13,FR5;FMOV.S @R10,FR3;FMOV.S FR5,FR2;FSUB FR5,FR3',
                'ADD R11,R10;ADD R11,R13;FMOV.S @R10,FR3;FMOV.S @R13,FR5;FSUB FR5,FR3;FMOV.S FR5,FR2')
            sub('MOV #36,R0;MOV R10,R3;FMOV.S FR2,@(R0,R4);MOV #8,R0;FMOV.S @(R0,R10),FR3;MOV R13,R1;FMOV.S @(R0,R13),FR5;MOV #40,R0;ADD #16,R1;FSUB FR5,FR3;FMOV.S FR5,FR2;ADD #16,R3',
                'MOV #36,R0;MOV R13,R1;MOV R10,R3;ADD #16,R1;ADD #16,R3;FMOV.S FR2,@(R0,R4);MOV #8,R0;FMOV.S @(R0,R10),FR3;FMOV.S @(R0,R13),FR5;MOV #40,R0;FSUB FR5,FR3;FMOV.S FR5,FR2')
            sub('MOV.L @(4,R15),R3;MOV #4,R0;MOV.L @R15,R1','MOV #4,R0;MOV.L @(4,R15),R3;MOV.L @R15,R1')
            sub('MOV #60,R0;FMOV.S FR5,FR2;FSUB FR5,FR3;FMAC FR0,FR3,FR2;FMOV.S FR2,@(R0,R4);ADD #1,R7',
                'FMOV.S FR5,FR2;FSUB FR5,FR3;FMAC FR0,FR3,FR2;MOV #60,R0;ADD #1,R7;FMOV.S FR2,@(R0,R4)')
        if f in ('L1026','L1071'):
            curr='R12' if f=='L1026' else 'R13'
            first_instr=f'MOV #32,R0;MOV.L {prev};MOV.L {reg},@({first},R15);FMOV.S @(R0,{reg}),FR5;MOV.L @{curr},{reg};FMOV.S FR5,FR2;FMOV.S @(R0,{reg}),FR3;FSUB FR5,FR3'
            sub(first_instr,first_instr.replace('FMOV.S FR5,FR2;FMOV.S @(R0,'+reg+'),FR3;FSUB FR5,FR3','FMOV.S @(R0,'+reg+'),FR3;FSUB FR5,FR3;FMOV.S FR5,FR2'))
        if f=='L1026':
            sub('FMAC FR0,FR3,FR2;MOV #36,R0;MOV R10,R2;MOV R12,R1;ADD #16,R2;ADD #16,R1',
                'MOV #36,R0;MOV R12,R1;MOV R10,R2;ADD #16,R2;ADD #16,R1;FMAC FR0,FR3,FR2')
            sub('MOV #48,R0;MOV.L R2,@R15;FMOV.S @R2,FR5;MOV.L R1,@(4,R15);FMOV.S @R1,FR3;FMOV.S FR5,FR2;FSUB FR5,FR3;FMAC FR0,FR3,FR2;FMOV.S FR2,@(R0,R4);MOV.L @R15,R2;MOV #4,R0',
                'MOV.L R2,@R15;FMOV.S @R2,FR5;MOV.L R1,@(4,R15);FMOV.S @R1,FR3;FMOV.S FR5,FR2;FSUB FR5,FR3;FMAC FR0,FR3,FR2;MOV #48,R0;FMOV.S FR2,@(R0,R4);MOV #4,R0;MOV.L @R15,R2')
            sub('MOV #60,R0;FMOV.S FR5,FR2;FSUB FR5,FR3;FMAC FR0,FR3,FR2;ADD #1,R7',
                'FMOV.S FR5,FR2;FSUB FR5,FR3;FMAC FR0,FR3,FR2;MOV #60,R0;ADD #1,R7')
        parts.append(part)
    body=''.join(parts)
    # The original assembly's explicit pool reserves are initialized zero padding.
    body=re.sub(r'(?m)^([ 	]*)\.RES\.W[ 	]+1[ 	]*$',r'\1.DATA.W     0',body)
    directive=r'(?m)^[ \t]*\.(IMPORT|EXPORT)[ \t]+(\w+)[ \t]*\n'
    globals=dict((n,op) for op,n in re.findall(directive,text))
    body=re.sub(directive,'',body)
    local=set(re.findall(r'(?m)^(\w+):',body))
    tokens=set(re.findall(r'\b[_A-Za-z]\w*\b',re.sub(r';[^\n]*','',body)))
    for n in sorted(tokens-local):
        if re.fullmatch(r'L\d+',n):
            name='_us_njmodel_'+n
            if name not in imports:raise ValueError(f'unknown compiler label {n}')
            body=re.sub(r'\b'+n+r'\b',name,body)
            decls[name]='IMPORT'
        elif globals.get(n)=='IMPORT':
            decls[n]='IMPORT'
    for n in names[:-1]:
        name='_us_njmodel_'+n
        body=re.sub(r'\b'+n+r'\b',name,body)
        decls[name]='EXPORT'
    return ''.join(f'          .{op:<10} {n}\n' for n,op in decls.items())+'          .SECTION    PCLIP,CODE,ALIGN=4\n'+body+'          .END\n'




def assemble_model_render(path):
    """Cross-section PC-relative literals are checked by LNK and the raw proof."""
    obj=path.with_suffix(".obj")
    argv=[*filter(None, [link.WIBO]), str(link.R32 / "asmsh.exe"),
          link.dos(path), f"-object={link.dos(obj)}", "-cpu=sh4", "-endian=little", "-sjis", "-private"]
    proc=subprocess.run(argv,capture_output=True,text=True,errors="replace")
    log=proc.stdout+proc.stderr
    errors=re.findall(r"(?m)^[^\n]*?:\s*(\d+)\s*\(([WEF])\)",log)
    if (proc.returncode or not obj.is_file()
            or any((code,kind) not in {("874","W"),("875","W")} for code,kind in errors)):
        raise ValueError(f"{path}: Ninja render assembly failed: {log}")
    return obj


def extract_texture_names(text):
    sections=list(re.finditer(r'(?m)^[ \t]*\.SECTION[ \t]+(\w+),[^\n]*\n',text))
    if [m[1] for m in sections]!=['P','D','C','B']:
        raise ValueError('unexpected texture section layout')
    start,end=sections[2].start(),sections[3].start()
    s=text[start:end]
    if re.search(r'(?m)^[ \t]*\.(IMPORT|EXPORT)[ \t]+',s):
        raise ValueError('texture name section has inline imports or exports')
    return s+'          .END\n'

def align_kamui_device_constants(obj):
    """Kamui's US display table contains strings and longs, aligned to four."""
    expected = section_table(obj)
    size, alignment, code = expected["C"]
    if (alignment, code) != (8, False):
        raise ValueError(f"{obj}: expected eight-aligned data section C")
    fixed = bytearray(obj.read_bytes())
    changes = 0
    for offset, record in records(obj):
        if record[0] == (0x80 | SECTIONS) and record[18:-1] == b"\x01C":
            if record[11:15] != alignment.to_bytes(4, "big"):
                raise ValueError(f"{obj}: changed C section record")
            fixed[offset + 14] = 4
            fixed[offset + len(record) - 1] = (record[-1] + 4) & 0xff
            changes += 1
    if changes != 1:
        raise ValueError(f"{obj}: missing C section record")
    aligned = obj.with_name("device_aligned.obj")
    aligned.write_bytes(fixed)
    if (section_table(aligned) != expected | {"C": (size, 4, False)}
            or references(aligned) != references(obj) or definitions(aligned) != definitions(obj)):
        raise ValueError(f"{obj}: unexpected metadata change while aligning C")
    return aligned


def shc_code_alignment(path, lead=0):
    """SHC's object output pads code to an alignment with H'0900 halfwords,
    where asmsh's .ALIGN pads with NOPs. Replace each .ALIGN in a code
    section of path with the halfwords it pads, from asmsh's listing. lead
    is where the code starts past an alignment boundary of 32, when it is
    placed at an address the section's own alignment doesn't give."""
    lis = path.with_suffix(".lis")
    scratch = path.with_name(path.stem + "_align.obj")
    listed = path.with_name(path.stem + "_align.src")
    source_lines = path.read_text(encoding="latin-1").split("\n")
    first = next(i for i, l in enumerate(source_lines) if re.match(r"\s*\.SECTION\s+\w+,CODE", l))
    if lead:
        # the lead shares the header's line, so the listing keeps the numbers
        source_lines[first] += f"\n          .RES.B      {lead}"
    listed.write_text("\n".join(source_lines), encoding="latin-1")
    argv = [*filter(None, [link.WIBO]), str(link.R32 / "asmsh.exe"), link.dos(listed),
            f"-object={link.dos(scratch)}", "-cpu=sh4", "-endian=little", "-sjis", "-private",
            f"-list={link.dos(lis)}"]
    proc = subprocess.run(argv, capture_output=True, text=True, errors="replace")
    if proc.returncode or not lis.is_file():
        raise ValueError(f"{path}: listing failed: {proc.stdout}{proc.stderr}")
    pads, end, code = {}, 0, False
    for line in lis.read_text(encoding="latin-1").splitlines():
        m = re.match(r"\s*\d+ ([0-9A-F]{8}) ([0-9A-F]*)\s+(\d+)\s(.*)$", line)
        if not m:
            continue
        addr, data, number, source = int(m[1], 16), m[2], int(m[3]), m[4]
        if lead and number == first + 2:
            continue
        if lead and number > first + 2:
            number -= 1
        section = re.match(r"\s*\.SECTION\s+\w+,(\w+)", source)
        if section:
            code, end = section[1] == "CODE", 0
            continue
        if re.match(r"\s*\.ALIGN\b", source):
            if code and addr > end:
                if (addr - end) % 2:
                    raise ValueError(f"{path}: odd code alignment at line {number}")
                pads[number] = (addr - end) // 2
            elif code:
                pads[number] = 0
            continue
        if data:
            end = addr + len(data) // 2
    lines = path.read_text(encoding="latin-1").split("\n")
    for number, count in pads.items():
        if not re.match(r"\s*\.ALIGN\b", lines[number - 1]):
            raise ValueError(f"{path}: listing line {number} is not an alignment")
        lines[number - 1] = "".join("          .DATA.W     H'0900\n" for _ in range(count)).rstrip("\n")
    path.write_text("\n".join(lines), encoding="latin-1")


def range_file_preamble(text, inside, keep_data=False):
    """A function range's view of the file before its first function: the
    types, macros and prototypes as they are, but every variable declared
    extern, so the range reads them at their US addresses through imports.
    A static function outside the range becomes an extern one the same way.
    keep_data keeps the variables as the file defines them instead, for the
    one range that owns the file's data: SHC addresses a file's statics
    from one shared base, so extern ones change the code."""
    def function(m):
        return m[0] if m[2] in inside else "extern " + m[1] + ";"
    if keep_data:
        return re.sub(r"(?ms)^static\s+([^;{}=]*?\b(\w+)\s*\([^;{}]*\));", function, text)
    def data(m):
        return "extern " + m[2].strip() + ";"
    # definitions with an initializer, which may span lines
    text = re.sub(r"(?ms)^(static\s+)?([A-Za-z_][\w \*]*?\b\w+\s*(?:\[[^\]\n]*\]\s*)*)=[^;]*;", data, text)
    # static variables without one
    text = re.sub(r"(?m)^static\s+([^(=;{}\n]*);", lambda m: "extern " + m[1] + ";", text)
    text = re.sub(r"(?ms)^static\s+([^;{}=]*?\b(\w+)\s*\([^;{}]*\));", function, text)
    if re.search(r"(?m)^static\b[^(;]*;", text):
        raise ValueError("function range preamble keeps a static definition")
    return text


EXTRA_SDK_ROUTES = {
    "sofdec-r03-sj-mem": ('sdk/sofdec/sj_mem.c', '5.1r03', 'sdk/include,sdk,src,build/gen/sdk,build/gen/src', ('-fpu=single', '-size', '-extra=a=400'), (), ()),
    "sofdec-r03-sj-rbf": ('sdk/sofdec/sj_rbf.c', '5.1r03', 'sdk/include,sdk,src,build/gen/sdk,build/gen/src', ('-fpu=single', '-size', '-extra=a=400'), (), ()),
    "ninja-r03-texture-stride": ("sdk/ninja/njTexStride.c", "5.1r03",
        "sdk/include,sdk,src,build/gen/sdk,build/gen/src",
        ("-size", "-macsave=0", "-double=float", "-extra=a=0"), (), ()),
    "kamui-r31-framebuffer-tables": ("sdk/ninja/fballoc_kamui_lib.c", "5.0r31",
        "sdk/include,sdk,src,build/gen/sdk,build/gen/src",
        ("-fpu=single", "-speed", "-macsave=0", "-extra=a=1800"), ("C", "D"), ()),
    "sdk-r10-adx-state": ("sdk/sofdec/adx_inis.c", "5.0r10",
        "sdk/include,sdk,modules,.,build/gen/sdk,build/gen/modules,build/gen/loader",
        ("-section=p=PSG,c=CSG,d=DSG,b=BSG",), ("DSG",), ()),
    "sdk-r32-gdfsdir": ("sdk/shinobi/gdfsdir.c", "5.0r32", "sdk/include,sdk",
        ("-fpu=single", "-size", "-section=p=PSG,c=CSG,d=DSG,b=BSG"), (), ()),
    "kamui-r31-texture-tables": ("sdk/ninja/kmtex_kamui_lib.c", "5.0r31",
        "sdk/include,sdk,src,build/gen/sdk,build/gen/src",
        ("-speed", "-macsave=0", "-double=float", "-extra=a=1800"), ("C",), ()),
    "kamui-r31-vertex-tables": ("sdk/ninja/kmvertex_kamui_lib.c", "5.0r31",
        "sdk/include,sdk,src,build/gen/sdk,build/gen/src",
        ("-speed", "-macsave=0", "-double=float", "-extra=a=1800"), ("C", "D"), ()),
    "kamui-r31-vertex-context": ("sdk/ninja/kmvertex_kamui_lib.c", "5.0r31",
        "sdk/include,sdk,src,build/gen/sdk,build/gen/src",
        ("-speed", "-macsave=0", "-double=float", "-extra=a=1800"), (), ("vertex-context",)),
    "ninja-r10-control": ("sdk/ninja/njControl.c", "5.0r10",
        "sdk/include,sdk,modules,.,build/gen/sdk,build/gen/modules,build/gen/loader",
        ("-section=p=PSG,c=CSG,d=DSG,b=BSG",), (), ("align-pool",)),
    "sdk-r10-pstm": ("sdk/shinobi/sd_pstm_play_mw.c", "5.0r10",
        "sdk/include,sdk,modules,.,build/gen/sdk,build/gen/modules,build/gen/loader",
        ("-section=p=PSG,c=CSG,d=DSG,b=BSG",), (), ()),
}


def audio_118(text):
    """Keep compiler-generated renderer code and the US error strings in link order."""
    # Don't emit either JP banner nor its pointer. Retain the US source messages,
    # the renderer's actual zero buffers and all code.
    before, group = text.split("          .SECTION    C,DATA,ALIGN=4\n")
    messages, bss = group.split("          .SECTION    B,DATA,ALIGN=4\n")
    labels = re.findall(r'(?m)^(L\d+):[ \t]*\n[ \t]*\.SDATA[ \t]+"(E12\d\d):', messages)
    if len(labels) != 21 or labels[0][1] != "E1201" or labels[-1][1] != "E1220":
        raise ValueError("unexpected renderer message inventory")
    messages = messages[messages.index(labels[0][0]+":"):messages.index("L642:")]
    return before+"          .SECTION    C,DATA,ALIGN=4\n"+messages+"          .SECTION    B,DATA,ALIGN=4\n"+bss


def select_sdk_tables(text, wanted):
    """Keep entire compiler-generated data sections and their declarations."""
    delimiters = list(re.finditer(
        r"(?m)^[ \t]*\.(?:SECTION[ \t]+(\w+),[^\n]*|END[ \t]*)\n", text))
    sections = [(m[1], text[m.start():n.start()]) for m, n in zip(delimiters, delimiters[1:])
                if m[1] in wanted]
    if sorted(s for s, _ in sections) != sorted(wanted):
        raise ValueError("unexpected SDK data section declarations")
    body = "".join(section for _, section in sections)
    decl = r"(?m)^[ \t]*\.(EXPORT|IMPORT)[ \t]+(\w+)[ \t]*\n"
    body = re.sub(decl, "", body)
    described = set(re.findall(r"(?m)^(\w+):", body))
    tokens = set(re.findall(r"\b[_A-Za-z]\w*\b", re.sub(r";[^\n]*", "", body)))
    exported = dict((n, op) for op, n in re.findall(decl, text))
    header = "".join(f"          .{op:<10} {n}\n" for n, op in exported.items()
                     if (n in described if op == "EXPORT" else n in tokens))
    return header + body + "          .END\n"


def native_kamui_header_emitters():
    """Emit US polygon headers for the same fields in kmvertex_kamui_lib.c."""
    def asm(s):
        ls=[]
        for t in s.strip().splitlines():
            if not t or t.startswith(';') or t.endswith(':'):
                ls.append(t)
            else:
                op,arg=t.split(' ',1) if ' ' in t else (t,'')
                if op=='FMOV' and '@' in arg:op='FMOV.S'
                ls.append(('          '+op.ljust(12)+arg).rstrip())
        return '\n'.join(ls)+'\n'
    def pad(n):
        return asm(".DATA.W "+",".join(["H'0900"]*n))
    def color_copy(src,dst,offset,order=""):
        # Hold raw float channel words in the context, without conversion.
        if src<=124: setup=f"MOV #{src},R0"
        else: setup="ADD #84,R0"
        return asm(f"""
{setup}
FMOV @(R0,R4),FR3
MOV #{offset},R0
{order}
FMOV FR3,@(R0,{dst})
""")
    def prefix_words(f):
        # First three generated parameter words.
        return asm(f"""
MOV.L @(16,{f}),R2
MOV {f},R{'14' if f=='R6' else '3'}
MOV.L {'KVSLongs+24' if f=='R6' else 'KMSLongs+20'},R1
ADD #16,R{'14' if f=='R6' else '3'}
MOV.L R2,@R4
ADD #4,R4
MOV.L @(20,{f}),R2
MOV.L R2,@R4
ADD #4,R4
MOV.L @(24,{f}),R2
MOV.L R2,@R4
MOV.L @R1,R0
""")
    def dispatch(x,then):
        s=asm(f"""
CMP/EQ #0,R0
BT/S {x}Plain
ADD #4,R4
""")
        for i,kind in ((1,'Intensity'),(2,'Offset'),(3,'Volumes'),(4,'IntensityVolumes')):
            s+=asm(f"CMP/EQ #{i},R0\nBT {x}{kind}")
        s+=asm(f"""
CMP/EQ #16,R0
BF {x}Other
BRA {x}Sprite
NOP
{x}Other:
BRA {then}
NOP
""")
        if x=="KMS":s+=asm(f"{x}Plain:\nBRA {then}\nADD #16,R4")
        return s
    def argb_ptr(base,at,setup1="",setup2="",extra=""):
        return asm(f"""
MOV #{at},R0
{setup1}
FMOV @(R0,{base}),FR3
MOV #{at+4},R0
FMUL FR4,FR3
FTRC FR3,FPUL
FMOV @(R0,{base}),FR3
FMUL FR4,FR3
STS FPUL,R1
FTRC FR3,FPUL
SHLL16 R1
SHLL8 R1
STS FPUL,R0
SHLL16 R0
OR R0,R1
MOV #{at+8},R0
FMOV @(R0,{base}),FR3
FMUL FR4,FR3
FTRC FR3,FPUL
STS FPUL,R0
SHLL8 R0
OR R0,R1
MOV #{at+12},R0
FMOV @(R0,{base}),FR3
{setup2}
FMUL FR4,FR3
FTRC FR3,FPUL
STS FPUL,R0
OR R0,R1
MOV.L R1,@R4
{extra}
""")
    def cases(x,f,vol,sink):
        s=asm(f"""
{x}Intensity:
MOV {vol},R2
MOV.L @(16,R2),R0
MOV {f},R1
MOV.L R0,@R4
ADD #4,R4
MOV.L @(36,R1),R0
MOV.L R0,@R4
ADD #4,R4
MOV.L @(40,R1),R0
MOV.L R0,@R4
ADD #4,R4
BRA {x}LastIntensity
ADD #44,R1
{x}Offset:
MOV {vol},R2
ADD #16,R2
MOV.L @R2,R0
ADD #16,R4
MOV {f},R1
MOV.L R0,@R4
ADD #4,R4
""")
        for off in (36,40,44,48,52,56):
            s+=asm(f"MOV.L @({off},R1),R0")
            if off==56:s+=asm("ADD #60,R1")
            s+=asm("MOV.L R0,@R4\nADD #4,R4")
        s+=asm(f"""
{x}LastIntensity:
MOV.L @R1,R0
BRA {x}FinishIntensity
MOV.L R0,@R4
{x}Volumes:
MOV #68,R0
MOV.L @(R0,{f}),R2
MOV #72,R0
MOV.L R2,@R4
ADD #4,R4
MOV.L @(R0,{f}),R2
MOV.L R2,@R4
BRA {sink}
ADD #12,R4
{x}IntensityVolumes:
MOV #68,R0
MOV {f},R1
MOV.L @(R0,{f}),R2
MOV #72,R0
MOV.L R2,@R4
ADD #4,R4
MOV.L @(R0,{f}),R2
MOV.L R2,@R4
ADD #12,R4
MOV.L @(32,R1),R1
MOV.L R1,@R4
""")
        for off in (36,40,44,80,84,88,92):
            s+=asm(f"MOV {f},R1")
            if off<=60:s+=asm(f"MOV.L @({off},R1),R1")
            else:s+=asm(f"ADD #{off},R1\nMOV.L @R1,R1")
            s+=asm("ADD #4,R4\nMOV.L R1,@R4")
        s+=asm(f"""
{x}FinishIntensity:
BRA {sink}
ADD #4,R4
{x}Sprite:
MOVA {x}FloatPool,R0
FMOV @R0,FR4
""")
        s+=argb_ptr(vol,16,setup2=f"MOV {f},{vol}",extra="ADD #4,R4")
        s+=argb_ptr(vol,32,setup1=f"ADD #16,{vol}")
        s+=asm(f"""
BRA {sink}
ADD #12,R4
{x}ModifierList:
MOV #64,R0
MOV.L @(R0,{f}),R1
MOV.L R1,@R4
ADD #28,R4
""")
        return s

    s=asm("""
_kmSetVertexRenderState:
; Save the polygon's first volume and normalize opaque blend bits.
MOV.W KVSWordPool,R0
MOV.L KVSLongs,R6
MOV.L KVSLongs+4,R7
MOV.L R14,@-R15
MOV.L @(R0,R4),R3
ADD #4,R0
MOV.L R3,@R6
MOV.L @(R0,R4),R2
ADD #4,R0
MOV.L R2,@(16,R6)
MOV.L @(R0,R4),R3
MOV.L R3,@(20,R6)
MOV.L @R6,R0
SHLR16 R0
SHLR8 R0
TST #7,R0
BF KVSTexture
MOV R6,R5
ADD #16,R5
MOV.L @(4,R5),R2
MOV.L KVSLongs+8,R3
AND R3,R2
OR R7,R2
MOV.L R2,@(4,R5)
KVSTexture:
MOV.W KVSWordPool+2,R0
MOV.L @(R0,R4),R3
MOV #112,R0
MOV.L R3,@(24,R6)
FMOV @(R0,R4),FR3
MOV #32,R0
FMOV FR3,@(R0,R6)
""")
    for idx in range(1,8):
        s+=color_copy(112+idx*4,"R6",32+idx*4,
                        "MOV.L KVSLongs+16,R2" if idx==7 else "")
    s+=asm("""
ADD #100,R0
MOV.L @(R0,R4),R3
MOV #64,R0
MOV.L KVSLongs+12,R5
MOV.L R3,@(R0,R6)
MOV #32,R3
MOV.L @R6,R14
MOV R5,R4
AND R14,R2
SHLR16 R2
AND R14,R7
SHLR2 R2
AND R14,R0
SHLR16 R7
SHLR2 R0
SHLR8 R7
AND R14,R3
SHLR2 R2
SHLR2 R3
SHLR R0
OR R2,R7
SHLR R3
OR R0,R7
OR R3,R7
MOV #16,R3
AND R14,R3
SHLR2 R3
SHLR R3
OR R3,R7
MOV.L KVSLongs+20,R0
MOV #4,R3
MOV.L KVSLongs+24,R2
AND R14,R3
SHLR2 R3
OR R3,R7
SHLL2 R7
MOV.L @(R0,R7),R3
MOV.L KVSLongs+28,R7
MOV.L R3,@R2
MOV.L @R6,R3
MOV.L R3,@R4
MOV.L KVSLongs+32,R3
MOV.L @R6,R2
AND R3,R2
SHLR16 R2
SHLR8 R2
MOV R2,R0
TST #1,R0
MOV.L R2,@R7
BT/S KVSMain
ADD #4,R4
BRA KVSModifierList
NOP
KVSMain:
""")+prefix_words("R6")+dispatch("KVS","KVSFinish")+pad(2)+asm("""
KVSWordPool:
.DATA.W 144,156
KVSLongs:
.DATA.L L409,H'20000000,H'03FFFFFF,_kmiGlobalWork,H'01000000
.DATA.L L408,L410,_kmiCurrentListType,H'07000000
""")+pad(12)+asm("""
KVSPlain:
BRA KVSFinish
ADD #16,R4
""")+cases("KVS","R6","R14","KVSFinish")+asm("""
KVSFinish:
MOV.L @R7,R3
SUB R5,R4
MOV.L KVSFloatPool+4,R6
MOV #0,R0
MOV.L R3,@R6
MOV.L R4,@(4,R6)
RTS
MOV.L @R15+,R14
""")+pad(3)+asm("""
KVSFloatPool:
.FDATA.S F'255.0
.DATA.L _kmiCurrentListState
""")+pad(12)
    s+=asm("""
_kmSetModifierRenderState:
; Update only the second volume, then dispatch the same header formats.
MOV.W KMSWordPool,R0
MOV.L KMSLongs,R5
MOV.L @(R0,R4),R3
MOV #68,R0
MOV.L KMSLongs+4,R6
MOV.L R3,@(R0,R5)
ADD #88,R0
MOV.L @(R0,R4),R2
MOV #72,R0
MOV.L KMSLongs+12,R3
MOV.L R2,@(R0,R5)
""")
    for idx in range(4):
        s+=color_copy(112+idx*4,"R5",80+idx*4,"MOV R6,R4" if idx==3 else "")
    s+=asm("""
MOV.L @R5,R7
MOV.L KMSLongs+8,R0
AND R7,R3
SHLR16 R3
MOV.L KMSLongs+16,R1
SHLR8 R3
MOV.L KMSLongs+20,R2
AND R7,R1
SHLR16 R1
SHLR2 R1
SHLR2 R1
OR R1,R3
""")
    for field,sh in ((64,3),(32,3),(16,3),(4,2)):
        s+=asm(f"MOV #{field},R1\nAND R7,R1\nSHLR2 R1")
        if sh==3:s+=asm("SHLR R1")
        s+=asm("OR R1,R3")
    s+=asm("""
SHLL2 R3
MOV.L @(R0,R3),R3
MOV.L R3,@R2
MOV.L @R5,R3
MOV.L R3,@R4
MOV.L @R5,R2
MOV.L KMSLongs+28,R3
MOV.L KMSLongs+24,R7
AND R3,R2
SHLR16 R2
SHLR8 R2
MOV R2,R0
TST #1,R0
MOV.L R2,@R7
BT/S KMSMain
ADD #4,R4
BRA KMSModifierList
NOP
KMSMain:
""")+prefix_words("R5")+dispatch("KMS","KMSFinish")+pad(4)+asm("""
KMSWordPool:
.DATA.W 152,0
KMSLongs:
.DATA.L L409,_kmiGlobalWork,L408,H'20000000,H'01000000,L410
.DATA.L _kmiCurrentListType,H'07000000
""")+pad(14)+cases("KMS","R5","R3","KMSFinish")+asm("""
KMSFinish:
MOV.L @R7,R3
SUB R6,R4
MOV.L KMSFloatPool+4,R5
MOV.L R3,@R5
MOV.L R4,@(4,R5)
RTS
MOV #0,R0
_kmSetStripLength:
MOV.L KMSFloatPool+8,R3
MOV.L R4,@R3
RTS
MOV #0,R0
_kmSetCheapShadowMode:
STS.L PR,@-R15
MOV.L KMSFloatPool+12,R5
CMP/PZ R4
BT/S KMSShadowEnable
MOV #1,R6
BRA KMSShadowWrite
MOV.L R6,@R5
""")+pad(11)+asm("""
KMSFloatPool:
.FDATA.S F'255.0
.DATA.L _kmiCurrentListState,_kmiDeviceExtension+H'1DC,L406
""")+pad(8)+asm("""
KMSShadowEnable:
MOV #0,R3
MOV.L R3,@R5
KMSShadowWrite:
MOV.L @R5,R2
EXTU.B R4,R4
MOV.L L829,R3
SUB R2,R6
SHLL8 R6
MOV R6,R5
OR R4,R5
JSR @R3
MOV #116,R4
LDS.L @R15+,PR
RTS
MOV #0,R0
""")
    return s


def kamui_legacy_code_alignment(source, location=0):
    """Emit the US SDK's 16-bit code pad for SHC's assembly alignment."""
    lines = []
    for line in source.splitlines(keepends=True):
        operation = line.split(";", 1)[0].strip()
        if not operation:
            lines.append(line)
            continue
        opcode, *operands = operation.split(None, 1)
        if opcode == ".ALIGN":
            alignment = int(operands[0])
            if alignment not in (4, 8, 16, 32) or location % 2:
                raise ValueError("unexpected Kamui code alignment")
            count = ((-location) % alignment) // 2
            if count:
                lines.append("          .DATA.W     " + ",".join(["H'0900"] * count) + "\n")
            location += 2 * count
            continue
        if opcode in (".DATA.W", ".DATA.L", ".FDATA.S"):
            location += (2 if opcode == ".DATA.W" else 4) * len(operands[0].split(","))
        elif opcode.startswith("."):
            raise ValueError(f"unexpected Kamui code directive: {opcode}")
        elif not opcode.endswith(":"):
            location += 2
        lines.append(line)
    return "".join(lines)


def native_kamui_create_global_parameter():
    """US scheduling of CREATE_GLOBAL_PARAMETER for the fixed polygon header."""
    def asm(source):
        lines = []
        for line in source.strip().splitlines():
            if not line or line.startswith(";") or line.endswith(":"):
                lines.append(line)
                continue
            opcode, _, operands = line.partition(" ")
            if opcode == "FMOV" and "@" in operands:
                opcode = "FMOV.S"
            if opcode == "NOP":
                operands = ""
            lines.append(("          " + opcode.ljust(12) + operands).rstrip())
        return "\n".join(lines) + "\n"

    def copy_word(offset, scratch="R0"):
        """Append a face or offset channel's float bits."""
        return asm(f"MOV.L @({offset},R1),{scratch}\nMOV.L {scratch},@R4\nADD #4,R4")

    def sprite_color(first, second_base=False):
        """Multiply four color channels by 255 and pack ARGB."""
        setup = "ADD #16,R3\n" if second_base else ""
        finish = "MOV R6,R3\n" if not second_base else ""
        return asm(f"""
MOV #{first},R0
{setup}FMOV @(R0,R3),FR3
MOV #{first + 4},R0
FMUL FR4,FR3
FTRC FR3,FPUL
FMOV @(R0,R3),FR3
FMUL FR4,FR3
STS FPUL,R1
FTRC FR3,FPUL
SHLL16 R1
SHLL8 R1
STS FPUL,R0
SHLL16 R0
OR R0,R1
MOV #{first + 8},R0
FMOV @(R0,R3),FR3
FMUL FR4,FR3
FTRC FR3,FPUL
STS FPUL,R0
SHLL8 R0
OR R0,R1
MOV #{first + 12},R0
FMOV @(R0,R3),FR3
{finish}FMUL FR4,FR3
FTRC FR3,FPUL
STS FPUL,R0
OR R0,R1
MOV.L R1,@R4
""")

    # HEADER_TYPE extracts six defined bits, yielding an index in 0..63.
    body = asm("""
_kmiCreateGlobalParameter:
MOV.L CGPGlobals+4,R6
MOV.L CGPGlobals+16,R1
MOV.L @R6,R7
MOV.L CGPGlobals+12,R3
AND R7,R1
MOV.L CGPGlobals,R5
SHLR16 R1
MOV.L CGPGlobals+8,R0
AND R7,R3
MOV R5,R4
SHLR2 R1
SHLR16 R3
SHLR2 R1
SHLR8 R3
OR R1,R3
""")
    for mask, shift2 in ((64, True), (32, True), (16, True), (4, False)):
        body += asm(f"MOV #{mask},R1\nAND R7,R1\nSHLR2 R1")
        if shift2:
            body += asm("SHLR R1\nOR R1,R3")
    body += asm("""
MOV.L CGPGlobals+20,R2
OR R1,R3
MOV.L CGPGlobals+24,R7
SHLL2 R3
MOV.L @(R0,R3),R3
MOV.L R3,@R2
MOV.L @R6,R3
MOV.L R3,@R4
MOV.L @R6,R2
MOV.L CGPGlobals+28,R3
AND R3,R2
SHLR16 R2
SHLR8 R2
MOV R2,R0
TST #1,R0
MOV.L R2,@R7
BT/S CGPInitialWords
ADD #4,R4
BRA CGPModifier
NOP
CGPInitialWords:
MOV.L @(16,R6),R2
MOV R6,R3
MOV.L CGPGlobals+20,R1
ADD #16,R3
MOV.L R2,@R4
ADD #4,R4
MOV.L @(20,R6),R2
MOV.L R2,@R4
ADD #4,R4
MOV.L @(24,R6),R2
MOV.L R2,@R4
MOV.L @R1,R0
CMP/EQ #0,R0
BT/S CGPPlain
ADD #4,R4
""")
    for mode, label in ((1, "Intensity"), (2, "Offset"), (3, "Volumes"), (4, "VolumeIntensity")):
        body += asm(f"CMP/EQ #{mode},R0\nBT CGP{label}")
    body += asm("""
CMP/EQ #16,R0
BF CGPDefault
BRA CGPSprite
NOP
CGPDefault:
BRA CGPFinish
NOP
CGPPlain:
BRA CGPFinish
ADD #16,R4
CGPIntensity:
MOV R3,R2
MOV.L @(16,R2),R0
MOV R6,R1
MOV.L R0,@R4
ADD #4,R4
""")
    body += "".join(copy_word(offset) for offset in (36, 40))
    body += asm("""
BRA CGPLastChannel
ADD #44,R1
CGPOffset:
MOV R3,R2
ADD #16,R2
MOV.L @R2,R0
ADD #16,R4
MOV R6,R1
MOV.L R0,@R4
ADD #4,R4
""")
    body += "".join(copy_word(offset) for offset in (36, 40, 44, 48, 52))
    body += asm("""
MOV.L @(56,R1),R0
ADD #60,R1
MOV.L R0,@R4
ADD #4,R4
CGPLastChannel:
MOV.L @R1,R0
BRA CGPAdvance
MOV.L R0,@R4
CGPVolumes:
MOV #68,R0
MOV.L @(R0,R6),R2
MOV #72,R0
MOV.L R2,@R4
ADD #4,R4
MOV.L @(R0,R6),R2
MOV.L R2,@R4
BRA CGPFinish
ADD #12,R4
CGPVolumeIntensity:
MOV #68,R0
MOV R6,R1
MOV.L @(R0,R6),R2
MOV #72,R0
MOV.L R2,@R4
ADD #4,R4
MOV.L @(R0,R6),R2
MOV.L R2,@R4
ADD #12,R4
MOV.L @(32,R1),R1
MOV.L R1,@R4
""")
    for offset in (36, 40, 44, 80, 84, 88, 92):
        load = (f"MOV.L @({offset},R1),R1"
                if offset <= 60 else f"ADD #{offset},R1\nMOV.L @R1,R1")
        body += asm(f"MOV R6,R1\n{load}\nADD #4,R4\nMOV.L R1,@R4")
    body += asm("""
CGPAdvance:
BRA CGPFinish
ADD #4,R4
.ALIGN 32
CGPGlobals:
.DATA.L _kmiGlobalWork,L409,L408,H'20000000,H'01000000,L410,_kmiCurrentListType,H'07000000
CGPSprite:
MOVA CGPScale,R0
FMOV @R0,FR4
""")
    body += sprite_color(16) + asm("ADD #4,R4") + sprite_color(32, True)
    body += asm("""
BRA CGPFinish
ADD #12,R4
CGPModifier:
MOV #64,R0
MOV.L @(R0,R6),R1
MOV.L R1,@R4
ADD #28,R4
CGPFinish:
MOV.L @R7,R3
SUB R5,R4
MOV.L CGPScale+4,R6
MOV.L R3,@R6
RTS
MOV.L R4,@(4,R6)
.ALIGN 32
CGPScale:
.FDATA.S F'255.0
.DATA.L _kmiCurrentListState
.ALIGN 32
""")
    return body


def schedule_ninja_control(source):
    """Retain the R10 instructions and choose their release scheduling."""
    def reorder(text, first, last, expected_count, order):
        start = text.index(first + ":")
        stop = text.index(last + ":", start)
        body = text[start:stop].splitlines(keepends=True)
        instructions = [i for i, line in enumerate(body)
                        if re.match(r"^[ \t]+[A-Z][A-Z0-9./]*[ \t]*", line)]
        if len(instructions) != expected_count or sorted(order) != list(range(len(order))):
            raise ValueError(f"unexpected Ninja control schedule at {first}")
        fragment = [body[i] for i in instructions[:len(order)]]
        for position, old_position in zip(instructions, order):
            body[position] = fragment[old_position]
        return text[:start] + "".join(body) + text[stop:]

    # These three regions have no control-flow changes: the first stores
    # vertex state/default ARGB, the second loads the destination of the four
    # color words, and the third computes the signed depth range.
    source = reorder(source, "_njInit3D", "_njControl3D", 24,
                     (2,0,8,3,7,4,5,11,6,1,9,10,12,13,15,17,14,16))
    source = reorder(source, "_njSetConstantMaterial", "_njSetDepthQueue", 13, (1,0))
    source = reorder(source, "_njSetDepthQueue", "L679", 14, (5,2,4,1,3,0))
    # The assembler-aligned float/address pool begins after two explicit
    # zero halfwords. Materialize them so the proof does not rely on holes.
    source, n = re.subn(r"(?m)^[ \t]+\.RES\.W[ \t]+1[ \t]*$",
                        "          .DATA.W     H'0000", source)
    if n != 2:
        raise ValueError("unexpected Ninja control pool alignment")
    return source


def build_extra_sdk(root, source, recipe, native_headers=False,
                    native_global_parameter=False, native_convert_uv_tail=False,
                    native_control_schedule=False):
    expected, version, includes, flags, sections, patches = EXTRA_SDK_ROUTES[recipe]
    if source != expected:
        raise ValueError(f"{source}: unexpected source for {recipe}")
    copy = root / Path(source).name
    copy.write_bytes(Path(source).read_bytes())
    kit = Path(f"tools/shc-v{version}")
    assembly = bool(sections or patches)
    obj = copy.with_suffix(".src" if assembly else ".obj")
    code = "asmcode" if assembly else "machinecode"
    cmd = [*filter(None, [link.WIBO]), str(kit / "shc.exe"), copy.as_posix(),
           f"-objectfile={obj.as_posix()}", f"-code={code}", "-cpu=sh4", "-endian=little",
           "-define=DREAMCAST,SA_US", *flags]
    env = dict(os.environ, SHC_LIB=kit.as_posix(), SHC_TMP=root.as_posix(), SHC_INC=includes)
    proc = subprocess.run(cmd, env=env, capture_output=True, text=True, errors="replace")
    log = proc.stdout + proc.stderr
    if proc.returncode or re.search(r" \([EF]\) ", log) or not obj.is_file():
        raise ValueError(f"{source}: SDK compile failed: {log}")
    if sections:
        filtered = root / "sdk_tables.src"
        tables = select_sdk_tables(obj.read_text(encoding="latin-1"), sections)
        if recipe == "kamui-r31-vertex-tables":
            # The US linker placed the initialized vertex table at a four-byte
            # boundary. Change section alignment, not its compiler output.
            tables, count = re.subn(r"(?m)^([ \t]*\.SECTION\s+D,DATA,ALIGN=)8$",
                                    r"\g<1>4", tables)
            if count != 1:
                raise ValueError("unexpected Kamui vertex table alignment")
        filtered.write_bytes(tables.encode("latin-1"))
        obj = filtered
    if patches == ("vertex-context",):
        text = obj.read_text(encoding="latin-1")
        directive = r"(?m)^[ \t]*\.(EXPORT|IMPORT)[ \t]+(\w+)[ \t]*\n"
        key = "_kmiPutGlobalParam:"
        if text.count(key) != 1:
            raise ValueError("unexpected Kamui vertex context entry")
        before, body = text.split(key)
        prefix = native_kamui_header_emitters() if native_headers else "          .RES.W      14\n"
        if native_global_parameter:
            if not native_headers:
                raise ValueError("Kamui global parameter requires native header emitters")
            # Until kmProcessVertexRenderState is separately proved, reserve,
            # but do not claim, its space between the two native spans.
            prefix = (kamui_legacy_code_alignment(
                      native_kamui_create_global_parameter())
                      + "          .RES.W      992\n" + prefix)
        body = (prefix if native_headers else "") + key + body
        present = set(re.findall(r"(?m)^(\w+):", body))
        tokens = set(re.findall(r"\b\w+\b", re.sub(r";[^\n]*", "", body)))
        if tokens & (set(re.findall(r"(?m)^(\w+):", before)) - present):
            raise ValueError("vertex context now refers to omitted code or pools")
        header = "".join(f"          .{op:<10} {name}\n"
                         for op, name in re.findall(directive, before)
                         if name in (present if op == "EXPORT" else tokens))
        body, n = re.subn(r"(?m)^([ \t]*\.SECTION\s+D,DATA,ALIGN=)8$",
                          r"\g<1>4", body)
        if n != 1:
            raise ValueError("unexpected Kamui vertex table alignment")
        context = root / "vertex_context.src"
        # Code begins 28 bytes into its 32-aligned group. The reserved prefix
        # is not part of the function and is never counted as proved bytes.
        uv = ""
        if native_convert_uv_tail:
            start = before.index("_kmiConvertUVnum:")
            stop = before.index("_kmiCreateGlobalParameter:", start)
            converter = before[start:stop]
            # The preceding texture section owns the first six instructions'
            # address range. This fragment starts with the conditional branch
            # after the comparison to 16 and exports no entry symbol.
            tail = re.search(r"(?m)^[ \t]*CMP/EQ[ \t]+#16,R0[^\n]*\n"
                             r"(?=[ \t]*BF[ \t]+)", converter)
            if tail is None:
                raise ValueError("unexpected Kamui UV converter prologue")
            uv = ("          .SECTION    UV,CODE,ALIGN=4\n"
                  + kamui_legacy_code_alignment(converter[tail.end():], 12))
        context.write_bytes((header + uv + "          .SECTION    P,CODE,ALIGN=32\n"
                             + ("" if native_headers else prefix) + body).encode("latin-1"))
        return assemble_model_render(context)
    if patches:
        patched = root / "sdk_patched.src"
        subprocess.run(["build/shckit", "apply", *[v for patch in patches for v in ("-p", patch)],
                        "-o", str(patched), str(obj)], check=True)
        obj = patched
    if native_control_schedule:
        if recipe != "ninja-r10-control" or not assembly:
            raise ValueError("unexpected Ninja control layout profile")
        scheduled = root / "nj_control_us.src"
        scheduled.write_bytes(schedule_ninja_control(obj.read_text(encoding="latin-1")).encode("latin-1"))
        obj = scheduled
    return assemble(obj, "-sjis", "-private") if assembly else obj


def kamui_service_metrics(root, source):
    """Keep just the read-only system metrics routine and its own literal words."""
    if source != "sdk/ninja/kmsrvice_kamui_lib.c":
        raise ValueError(f"{source}: expected Kamui's service routines")
    copy = root / "kmmetrics.c"
    copy.write_bytes(Path(source).read_bytes())
    obj = compile_c(copy, Path("tools/shc-v5.1r03"), asm=True,
                    flags=("-size", "-double=float", "-macsave=0", "-extra=a=1800"),
                    includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
    text = obj.read_text(encoding="latin-1")
    at = text.index("_kmfGetInternalSystemMetrics:")
    stop = text.index("_kmfSetTimeOutCount:", at)
    code = text[at:stop]
    marker = re.search(r"(?m)^L454:[^\n]*\n", code)
    pool = re.search(r"(?m)^L471:[^\n]*\n((?:[ \t]+\.DATA\.L[^\n]*\n){12})", text)
    if marker is None or pool is None:
        raise ValueError("unexpected Kamui metrics compiler layout")
    words = pool[1].splitlines(keepends=True)
    if ("_kmiIntStatisticData" not in words[2]
            or not all("_kmiDeviceExtension" in s for s in words[:2] + words[3:])):
        raise ValueError("unexpected Kamui metrics pointer literals")
    head, tail = code[:marker.start()], code[marker.start():]
    # The linked US routine placed the two framebuffer cases around a
    # 32-aligned pool. The first two slots are another routine's, never proved
    # by this model.
    head = kamui_legacy_code_alignment(head + "          .ALIGN      32\n", 12)
    middle = "          .RES.W      4\nCMFirst:\n" + "".join(words[2:7])
    middle += kamui_legacy_code_alignment("          .ALIGN      32\n", 28)
    spacing = (
        (r"(?m)^([ \t]+MOV\.L[ \t]+)L471\+(8|12|16|20|24),",
         lambda m: f"{m[1]}CMFirst+{int(m[2])-8},", 5),
        (r"(?m)^([ \t]+MOV\.L[ \t]+)L471\+(28|24|32|36|40|44),",
         lambda m: f"{m[1]}CMSecond+{int(m[2])-24 if m[2]=='28' else (8 if m[2]=='24' else int(m[2])-20)},", 6),
    )
    # Overflow-independent destination offsets of the bounded five-list loop
    # are placed in the short pool, instead of sign-extending byte immediates.
    head, n1 = re.subn(spacing[0][0], spacing[0][1], head)
    tail, n2 = re.subn(spacing[1][0], spacing[1][1], tail)
    if (n1, n2) != (5, 6):
        raise ValueError("unexpected Kamui metrics literal accesses")
    for immediate, label in ((-128, "CMSecond"), (-108, "CMSecond+2")):
        mov = rf"(?m)^([ \t]+)MOV[ \t]+#{immediate},R3[ \t]*\n"
        extend = re.search(r"(?m)^[ \t]+EXTU\.B[ \t]+R3,R3[ \t]*\n", tail)
        at_mov = re.search(mov, tail)
        if extend is None or at_mov is None or extend.start() < at_mov.end():
            raise ValueError("unexpected Kamui metrics destination scheduling")
        tail = tail[:extend.start()] + tail[extend.end():]
        tail = re.sub(mov, rf"\g<1>MOV.W       {label},R3" + "\n", tail, count=1)
    previous = ("          .IMPORT     _kmiDeviceExtension\n"
                "          .IMPORT     _kmiIntStatisticData\n"
                "          .EXPORT     _kmfGetInternalSystemMetrics\n"
                "          .SECTION    P,CODE,ALIGN=4\n")
    late = ("          .SECTION    MP,CODE,ALIGN=4\n"
            "CMSecond:\n          .DATA.W     128,148\n"
            + words[7] + words[6] + "".join(words[8:12]))
    assembled = root / "km_metrics.src"
    assembled.write_bytes((previous + head + middle + tail + late
                           + "          .END\n").encode("latin-1"))
    return assemble_model_render(assembled)


def kamui_opb_masks(root, source, include_constants=False):
    """Build only the active-list count and object-pointer bitfield packers."""
    if source != "sdk/ninja/kmvtxbuf_kamui_lib.c":
        raise ValueError(f"{source}: expected Kamui's vertex layout source")
    copy = root / "opb_masks.c"
    copy.write_bytes(Path(source).read_bytes())

    def compile_asm(mode):
        path = compile_c(copy, Path("tools/shc-v5.1r03"), asm=True,
                         flags=(mode, "-double=float", "-macsave=0", "-extra=a=1800"),
                         includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        return path.read_text(encoding="latin-1")

    size = compile_asm("-size")
    speed = compile_asm("-speed")

    def split_routine(text, start, stop, split_label, pool_label, count):
        a = text.index(start + ":")
        z = text.index(stop + ":", a)
        fragment = text[a:z]
        split = re.search(rf"(?m)^{split_label}:[^\n]*\n", fragment)
        pool = re.search(rf"(?m)^{pool_label}:[^\n]*\n((?:[ \t]+\.DATA\.L[^\n]*\n){{{count}}})", fragment)
        end = re.search(r"(?m)^[ \t]+\.ALIGN[ \t]+32[ \t]*$", fragment[split.end():]) if split else None
        if split is None or pool is None or end is None:
            raise ValueError("unexpected Kamui render-list compiler layout")
        return fragment[:split.start()], fragment[split.start():split.end()+end.start()], pool[1].splitlines(keepends=True)

    def remap(text, old, mapping, count):
        text, n = re.subn(rf"\b{old}(?:\+([0-9]+))?\b",
                           lambda m:mapping[int(m[1] or 0)], text)
        if n != count:
            raise ValueError("unexpected Kamui render-list literal accesses")
        return text

    one_head, one_tail, one_pool = split_routine(size,
        "_kmiChkActiveListType", "_kmiGetPackOBPParam", "L871", "L993", 14)
    two_head, two_tail, two_pool = split_routine(speed,
        "_kmiGetPackOBPParam", "_kmiCopyDummyGlobalData", "L906", "L1010", 11)
    active = {44:"OPBMid",48:"OPBMid+4",52:"OPBMid+8"}
    before_cases = {0:"OPBMid+12",4:"OPBMid+16"}
    after_cases = {i:f"OPBLate+{i-8}" for i in range(8,41,4)}
    one_tail = remap(one_tail, "L993", active, 11)
    two_head = remap(two_head, "L1010", before_cases, 2)
    two_tail = remap(two_tail, "L1010", after_cases, 13)
    used_pool = one_pool[11:14] + two_pool[:2]
    if not all("_kmiDeviceExtension" in row for row in used_pool[:3]+used_pool[4:]):
        raise ValueError("unexpected Kamui render-list device pointers")
    if used_pool[3].split()[-1] != "L600":
        raise ValueError("unexpected Kamui render-list word table reference")
    table = re.search(r"(?m)^L600:[^\n]*\n([ \t]+\.DATA\.L[^\n]*\n)", speed)
    if table is None:
        raise ValueError("missing compiled render-list word table")
    table_text = table[1]
    if include_constants:
        # The linked constant group starts with the packer's size table.
        # The same compiler C section then holds the default list header
        # template and a separate size table for the native size evaluation.
        # Select their declarations only: neither consumer's code is included.
        extra = re.search(r"(?m)^L628:[^\n]*; static: initial[ \t]*\n"
                          r"([ \t]+\.DATA\.L[^\n]*\n)"
                          r"L657:[^\n]*\n([ \t]+\.DATA\.L[^\n]*\n)", speed)
        if extra is None or (extra[1].count(","), extra[2].count(",")) != (7, 3):
            raise ValueError("unexpected Kamui header template or size table")
        table_text += extra[1] + extra[2]
    pad = "          .ALIGN      32\n"
    body = ("          .IMPORT     _kmiDeviceExtension\n"
            "          .EXPORT     _kmiChkActiveListType\n"
            "          .EXPORT     _kmiGetPackOBPParam\n"
            "          .SECTION    P,CODE,ALIGN=4\n"
            + kamui_legacy_code_alignment(one_head + pad, 16)
            # Another routine's literal words occupy this interval. Reserve it
            # for the original addresses, but never materialize or claim it.
            + "          .RES.W      42\n" + kamui_legacy_code_alignment(pad, 20)
            + one_tail
            + kamui_legacy_code_alignment(two_head + pad, 22)
            + "OPBMid:\n" + "".join(used_pool)
            + kamui_legacy_code_alignment(pad, 20)
            + kamui_legacy_code_alignment(two_tail + pad)
            + "OPBLate:\n" + "".join(two_pool[2:])
            + kamui_legacy_code_alignment(pad, 4)
            + "          .SECTION    C,DATA,ALIGN=8\nL600:\n"
            + table_text + "          .END\n")
    out = root / "opb_calcs.src"
    out.write_bytes(body.encode("latin-1"))
    return assemble_model_render(out)


def build(root, spec, proof=None, unit='smodels'):
    mode = "discover" if proof is not None else "replay"
    entry = spec["code"]
    source = entry["source"]
    recipe = spec.get("recipe")
    if recipe in {"ninja-r32-asm", "ninja-r03-asm"}:
        sdk_source = Path(source)
        if sdk_source.parent != Path("sdk/ninja") or sdk_source.suffix != ".c":
            raise ValueError(f"{source}: expected Ninja C source")
        copy = root / sdk_source.name
        copy.write_bytes(sdk_source.read_bytes())
        kit = link.R32 if recipe == "ninja-r32-asm" else Path("tools/shc-v5.1r03")
        game = assemble(compile_c(copy, kit), "-private")
    elif recipe == "ninja-r03-camera-setup":
        if source != "sdk/ninja/njSetCamera.c":
            raise ValueError(f"{source}: expected Ninja camera setup")
        unit = root / "njSetCamera.c"
        unit.write_bytes(Path(source).read_bytes())
        asm = compile_c(unit, Path("tools/shc-v5.1r03"),
                        flags=("-double=float", "-size", "-macsave=0", "-extra=a=0"),
                        includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        out = root / "camera_us.src"
        out.write_bytes(camera_us_sections(asm.read_text(encoding="latin-1")).encode("latin-1"))
        game = assemble_model_render(out)
    elif recipe == "kamui-r03-dma-init-tail":
        if source != "sdk/ninja/dma_kamui_lib.c":
            raise ValueError(f"{source}: expected Kamui DMA code")
        unit = root / "dma_kamui_lib.c"
        unit.write_bytes(Path(source).read_bytes())
        asm = compile_c(unit, Path("tools/shc-v5.1r03"),
                        flags=("-speed", "-macsave=0", "-extra=a=800"),
                        includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        out = root / "dma_us.src"
        out.write_bytes(dma_us_selected_sections(asm.read_text(encoding="latin-1")).encode("latin-1"))
        game = assemble_model_render(out)
    elif recipe == "kamui-r03-driver-helpers":
        if source != "sdk/ninja/internal_kamui_lib.c":
            raise ValueError(f"{source}: expected Kamui driver code")
        unit = root / "internal_kamui_lib.c"
        unit.write_bytes(Path(source).read_bytes())
        asm = compile_c(unit, Path("tools/shc-v5.1r03"),
                        flags=("-size", "-macsave=0", "-extra=a=800"),
                        includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        out = root / "driver_us.src"
        compiler_text = asm.read_text(encoding="latin-1")
        assembled = kamui_driver_helpers_sections(compiler_text)
        if entry.get("complete_driver", False):
            init = kamui_driver_us_init(compiler_text)
            assembled = assembled.replace("          .SECTION    P,CODE,ALIGN=4\n",
                    init + "          .SECTION    P,CODE,ALIGN=4\n", 1)
            assembled = ("          .EXPORT     _kmiInitializeDriver\n"
                         "          .IMPORT     _kmi_profile_unsigned_fallback\n"
                         "          .IMPORT     _kmiInitializeBackGroundPlane\n"
                         "          .IMPORT     _kmiInitCallback\n"
                         "          .IMPORT     _memset\n" + assembled)
        out.write_bytes(assembled.encode("latin-1"))
        game = assemble_model_render(out)
    elif recipe in {"ninja-r03-sdk-model", "ninja-r03-point-loops", "ninja-r03-model-render-sections"}:
        sdk_source = Path(source)
        partial = recipe != "ninja-r03-sdk-model"
        if (sdk_source.parent != Path("sdk/ninja")
                or sdk_source.name not in {"njModelE.c", "njModelS.c", "njModel.c"}
                or (partial and sdk_source.name != "njModel.c")):
            raise ValueError(f"{source}: expected Ninja model library source")
        copy = root / sdk_source.name
        copy.write_bytes(sdk_source.read_bytes())
        compiler = Path("tools/shc-v5.1r03")
        asm = compile_c(copy, compiler, flags=("-double=float", "-size", "-macsave=0", "-extra=a=0"),
                        includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        patched = asm.with_name(asm.stem + "_patched.src")
        subprocess.run(["build/shckit", "apply", "-p", "drop-inline-align", "-p", "align-pool",
                        "-o", str(patched), str(asm)], check=True)
        if sdk_source.name == "njModelS.c":
            # The US pool base is the halfword before its first aligned long.
            # Do not reserve an extra full word around that base.
            text = patched.read_text(encoding="latin-1")
            pattern = (r"(?m)^([ \t]*\.ALIGN[ \t]+4[ \t]*\n)"
                       r"[ \t]*\.RES\.W[ \t]+1[^\n]*\n(L4410:[^\n]*\n)"
                       r"[ \t]*\.RES\.W[ \t]+1[^\n]*\n")
            text, changes = re.subn(pattern, r"\2\1", text)
            if changes != 1:
                raise ValueError(f"{source}: Ninja simple model pool boundary changed")
            # Native simple-polygon phases are four bytes earlier from
            # L4301; keep code and relocations intact, moving the reserve to
            # the next independently determined post-phase constant pool.
            pool = pattern.replace("L4410", "L4301")
            text, changed = re.subn(pool, r"\2\1", text)
            rest = (r"(?m)^([ \t]*\.ALIGN[ \t]+4[ \t]*\n"
                    r"[ \t]*\.RES\.W[ \t]+1[^\n]*\nL4408:[^\n]*\n)")
            text, restored = re.subn(rest, "          .RES.W      2\n" + r"\1", text)
            if changed != 1 or restored != 1:
                raise ValueError("Ninja simple-model phase pool changed")
            patched.write_bytes(text.encode("latin-1"))
        if recipe == "ninja-r03-model-render-sections":
            compiler_text = patched.read_text(encoding="latin-1")
            text = model_render_sections(compiler_text)
            if entry.get("render_units"):
                text = append_ninja_render_units(compiler_text, text, entry["render_units"], entry["imports"])
            if entry.get("smooth_cull_strip", False):
                text = extend_smooth_cull(compiler_text, text)
            if entry.get("smooth_texture_strips", False):
                text = extend_smooth_texture_strips(compiler_text, text)
            if entry.get("smooth_environment_strips", False):
                text = extend_smooth_environment_strips(compiler_text, text)
            if entry.get("flat_lit_strips", False):
                text = extend_flat_lit_strips(compiler_text, text)
            if entry.get("unlit_strips", False):
                text = extend_unlit_strips(compiler_text, text)
            if entry.get("flat_unlit_env_strips", False):
                text = extend_flat_unlit_env_strips(compiler_text, text)
            if entry.get("plain_unlit_strips", False):
                text = extend_plain_unlit_strips(compiler_text, text)
            if entry.get("near_checked_strips", False):
                text = extend_near_checked_strips(compiler_text, text)
            if entry.get("flat_near_strips", False):
                text = extend_flat_near_strips(compiler_text, text)
            if entry.get("unlit_near_strips", False):
                text = extend_unlit_near_strips(compiler_text, text)
            if entry.get("unlit_strip_tail", False):
                text = extend_unlit_strip_tail(compiler_text, text)
            if entry.get("constant_clips", False):
                text = extend_constant_clips(compiler_text, text)
            if entry.get("smooth_polygon_clip", False):
                text = extend_smooth_polygon_clip(compiler_text, text)
            if entry.get("textured_polygon_clip", False):
                text = extend_textured_polygon_clip(compiler_text, text)
            if entry.get("env_polygon_clip", False):
                text = extend_env_polygon_clip(compiler_text, text)
            if entry.get("unlit_tex_polygon_clip", False):
                text = extend_unlit_tex_polygon_clip(compiler_text, text)
            if entry.get("unlit_polygon_clips", False):
                text = extend_unlit_polygon_clips(compiler_text, text)
            if entry.get("model_wrappers", False):
                text = extend_model_wrappers(compiler_text, text)
            render = root / "model_sections.src"
            render.write_bytes(text.encode("latin-1"))
            game = assemble_model_render(render)
        else:
            if partial:
                text = model_point_loops(patched.read_text(encoding="latin-1"))
                patched = root / "point_loops.src"
                patched.write_bytes(text.encode("latin-1"))
            game = assemble(patched, "-sjis", "-private")
    elif recipe == "ninja-r03-print-debug":
        if source != "sdk/ninja/njDebug.c":
            raise ValueError(f"{source}: expected Ninja debug print source")
        unit = root / "njDebug.c"
        if entry.get("extended_print", False):
            unit.write_bytes(print_debug_extended_source(Path(source).read_text(encoding="ascii")).encode("ascii"))
        else:
            unit.write_bytes(Path(source).read_bytes())
        asm = compile_c(unit, Path("tools/shc-v5.1r03"),
                        flags=("-double=float", "-size", "-macsave=0", "-extra=a=0"),
                        includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        out = root / "print_sections.src"
        compiler_text = asm.read_text(encoding="latin-1")
        if entry.get("extended_print", False):
            sections = print_debug_extended_sections(compiler_text, decimal=entry.get("decimal_print", False))
        else:
            sections = print_debug_sections(compiler_text)
        out.write_bytes(sections.encode("latin-1"))
        game = assemble_model_render(out)
    elif recipe == "ninja-r03-clip-four":
        if source != "sdk/ninja/njModel.c":
            raise ValueError(f"{source}: expected Ninja main model source")
        unit = root / 'njModel.c'
        unit.write_bytes(Path(source).read_bytes())
        asm = compile_c(unit, Path("tools/shc-v5.1r03"),
                        flags=("-double=float", "-size", "-macsave=0", "-extra=a=0"),
                        includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        patched = root / 'clip_pool.src'
        subprocess.run(["build/shckit", "apply", "-p", "drop-inline-align",
                        "-p", "align-pool", "-o", str(patched), str(asm)], check=True)
        path = root / 'clip_four.src'
        path.write_bytes(clip_sections(patched.read_text(encoding="latin-1"), entry["imports"]).encode("latin-1"))
        game = assemble_model_render(path)
    elif recipe == "fog-editor-r03-whole":
        if source != "src/debug/fog_editor.c":
            raise ValueError(f"{source}: expected whole fog editor")
        os.environ.update(US_SCRATCH=root.as_posix(), US_SHC="5.1r03", US_EXTRA="1800")
        command = matcher.load_commands("1st_read")[source].replace("-code=machinecode", "-code=asmcode")
        game, log = matcher.compile_us(source, command)
        if game is None:
            raise ValueError(f"{source}: could not compile fog drawing: {log}")
    elif recipe == "fog-editor-r03-layout":
        if source != "src/debug/fog_editor.c":
            raise ValueError(f"{source}: expected fog editor")
        os.environ.update(US_SCRATCH=root.as_posix(), US_SHC="5.1r03", US_EXTRA="1800")
        command = matcher.load_commands("1st_read")[source].replace("-code=machinecode", "-code=asmcode")
        compiled, log = matcher.compile_us(source, command)
        if compiled is None:
            raise ValueError(f"{source}: could not generate assembly: {log}")
        text = compiled.with_suffix(".src").read_text(encoding="latin-1")
        directive = r"(?m)^[ \t]*\.(EXPORT|IMPORT)[ \t]+(\w+)[ \t]*\n"
        declarations = {n: op for op, n in re.findall(directive, text)}
        body = re.sub(directive, "", text)
        draw = re.search(r"(?m)^(\w+):[ \t]*; function: fog_draw[^\n]*\n", body)
        density = re.search(r"(?m)^(\w+):[ \t]*; function: fog_edit_density[^\n]*\n", body)
        data = re.search(r"(?m)^[ \t]*\.SECTION\s+D,DATA,", body)
        if not (draw and density and data and draw.start() < density.start() < data.start()):
            raise ValueError("fog editor's compiler function order changed")
        head, tail = body[:draw.start()], body[density.start():data.start()]
        remainder = head + tail + body[data.start():]
        active = set(re.findall(r"\b[_A-Za-z_]\w*\b", re.sub(r";[^\n]*", "", remainder)))
        removed = set(re.findall(r"(?m)^(\w+):", body[draw.start():density.start()]))
        if active & removed != {draw[1]}:
            raise ValueError("fog editor has new cross-function labels")
        # fog_draw has a different US extent; keep its original call target but
        # assemble the two other compiler groups at their own original positions.
        alias = "_us_fog_draw"
        declarations[alias] = "IMPORT"
        header = "".join(f"          .{op:<10} {name}\n" for name, op in declarations.items()
                         if name in active or name == alias)
        emitted = head + "          .SECTION    FP,CODE,ALIGN=32\n          .RES.W      5\n" + tail + body[data.start():]
        out = root / "fog_sections.src"
        out.write_bytes((header + re.sub(r"\b" + draw[1] + r"\b", alias, emitted)).encode("latin-1"))
        game = assemble_model_render(out)
    elif recipe == "texture-names-r03":
        if source != "src/system/texture.c":
            raise ValueError(f"{source}: expected the game's texture inventory")
        copy = root / Path(source).name
        copy.write_bytes(Path(source).read_bytes())
        asm = compile_c(copy, Path("tools/shc-v5.1r03"),
                        flags=("-speed", "-extra=a=1800", "-macsave=0"),
                        includes="sdk/include,src,modules,events,build/gen/src,build/gen/modules,"
                                 "build/gen/events,build/gen/sdk")
        names = root / "texture_names.src"
        names.write_bytes(extract_texture_names(asm.read_text(encoding="latin-1")).encode("latin-1"))
        game = assemble(names, "-sjis", "-private")
    elif recipe == "runtime-r03-float-wrappers":
        sdk_source = Path(source)
        if sdk_source.parent != Path("sdk/runtime") or sdk_source.name not in {
            "asinf.c", "atan2.c", "atan2f.c", "ceilf.c", "floorf.c"
        }:
            raise ValueError(f"{source}: expected a runtime float wrapper")
        copy = root / sdk_source.name
        copy.write_bytes(sdk_source.read_bytes())
        asm = compile_c(copy, Path("tools/shc-v5.1r03"), asm=True,
                        flags=(), includes="sdk/include,sdk")
        # SHC reserves the halfword needed to align the float/error literal
        # pool. The US object materializes this padding as zero.
        text, n = re.subn(r"(?m)^[ \t]+\.RES\.W[ \t]+1[ \t]*$",
                          "          .DATA.W     H'0000", asm.read_text(encoding="latin-1"))
        if n != 1:
            raise ValueError("unexpected runtime float literal pool alignment")
        out = root / (sdk_source.stem + "_us.src")
        out.write_bytes(text.encode("latin-1"))
        game = assemble_model_render(out)
    elif recipe == "kamui-r03-opb-masks":
        game = kamui_opb_masks(root, source, entry.get("native_opb_list_constants", False))
    elif recipe == "kamui-r03-system-metrics":
        game = kamui_service_metrics(root, source)
    elif recipe in {"kamui-r31-texture-prefix", "kamui-r31-texture-suffix"}:
        if source != "sdk/ninja/kmtex_kamui_lib.c":
            raise ValueError(f"{source}: expected Kamui's texture library")
        copy = root / "kmtex.c"
        copy.write_bytes(Path(source).read_bytes())
        prefix = recipe.endswith("-prefix")
        asm = compile_c(copy, Path("tools/shc-v5.0r31"),
                        flags=("-speed" if prefix else "-size", "-macsave=0", "-double=float", "-extra=a=1800"),
                        includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        text = asm.read_text(encoding="latin-1")
        start = "_kmLoadYUVTexture:" if prefix else "_kmFreeTexture:"
        if text.count(start) != 1:
            raise ValueError("texture library compiler unit boundary changed")
        head, tail = text.split(start)
        directive = r"(?m)^[ \t]*\.(EXPORT|IMPORT)[ \t]+(\w+)[ \t]*\n"
        if prefix:
            code = re.search(r"(?m)^[ \t]*\.SECTION[ \t]+P,CODE,", head)
            pool = re.search(r"(?m)^L1164:[^\n]*\n(?:[ \t]+\.DATA\.L[^\n]*\n){2}", tail)
            if not code or not pool:
                raise ValueError("texture prefix code or compiler-owned pool changed")
            body = (head[code.start():] + "          .SECTION    TPOOL,CODE,ALIGN=4\n"
                    + pool[0] + "          .END\n")
        else:
            body = "          .SECTION    P,CODE,ALIGN=32\n          .RES.W      4\n" + start + tail
        present = set(re.findall(r"(?m)^(\w+):", body))
        tokens = set(re.findall(r"\b\w+\b", re.sub(r";[^\n]*", "", body)))
        other = tokens & (set(re.findall(r"(?m)^(\w+):", text)) - present)
        decl = {name: op for op, name in re.findall(directive, text)
                if name in (present if op == "EXPORT" else tokens)}
        items = {"L406": "describe_surface", "L413": "load_mipmapped", "L415": "load_small_vq"}
        if prefix:
            if other != items.keys():
                raise ValueError("texture prefix dependencies changed")
            for name in sorted(items):
                alias = "_TX_" + name
                body = re.sub(r"\b" + name + r"\b", alias, body)
                decl[alias] = "IMPORT"
        else:
            if other or decl.pop("_kmGetTexture", None) != "EXPORT":
                raise ValueError("texture suffix compiler symbol inventory changed")
            # These three helpers really are the early code's call targets
            # in this independently placed suffix. The unfinished GetTexture
            # entry is kept local until its original boundary is known.
            for key, name in items.items():
                label = re.search(r"(?m)^(\w+):[ \t]*; function: " + name + r"\b", body)
                if not label:
                    raise ValueError("expected a compiler-produced texture helper")
                alias = "_TX_" + key
                body = re.sub(r"\b" + label[1] + r"\b", alias, body)
                decl[alias] = "EXPORT"
        emitted = root / "texture_sections.src"
        header = "".join(f"          .{op:<10} {name}\n" for name, op in decl.items())
        emitted.write_bytes((header + body).encode("latin-1"))
        game = assemble_model_render(emitted)
    elif recipe == "kamui-r31-interrupt-prefix":
        if source != "sdk/ninja/interupt_kamui_lib.c":
            raise ValueError(f"{source}: expected Kamui's interrupt library")
        copy = root / Path(source).name
        copy.write_bytes(Path(source).read_bytes())
        asm = compile_c(copy, Path("tools/shc-v5.0r31"),
                        flags=("-speed", "-macsave=0", "-extra=a=1800"),
                        includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        text = asm.read_text(encoding="latin-1")
        handler = re.search(r"(?m)^_kmiInterruptHandlerSH:\s*; function: kmiInterruptHandlerSH", text)
        data = re.search(r"(?m)^[ \t]*\.SECTION\s+D,DATA,", text)
        pool = re.search(r"(?m)^L807:[^\n]*\n(?:[ \t]+\.DATA\.L[^\n]*\n){7}", text)
        default = re.search(r"(?ms)^_kmiDefaultInterruptHandler:[^\n]*\n.*?(?=^L809:)", text)
        default_pool = re.search(r"(?m)^L809:[^\n]*\n(?:[ \t]+\.DATA\.L[^\n]*\n){4}", text)
        if not (handler and data and pool and default and default_pool
                and handler.start() < pool.start() < default.start() < default_pool.start() < data.start()):
            raise ValueError("Kamui interrupt prefix or shared literal pool changed")
        prefix, n_handler = re.subn(r"(?m)^([ \t]*)\.EXPORT[ \t]+_kmiInterruptHandlerSH[ \t]*$",
                                   r"\1.IMPORT     _kmiInterruptHandlerSH", text[:handler.start()])
        if n_handler != 1:
            raise ValueError("Kamui interrupt exported symbols changed")
        # The selected prefix shares part of one literal pool with the omitted handler.
        # Keep compiler expressions, but link the pool at its own US address.
        assembly = root / "interrupt_prefix.src"
        assembly.write_bytes((prefix + "          .SECTION    IPOOL,CODE,ALIGN=4\n"
                              + pool[0] + "          .SECTION    SDEF,CODE,ALIGN=4\n"
                              + "          .RES.W      1\n" + default[0]
                              + "          .SECTION    DPOOL,CODE,ALIGN=4\n"
                              + default_pool[0] + text[data.start():]).encode("latin-1"))
        game = assemble_model_render(assembly)
    elif recipe == "shinobi-vmsapi-r03-server":
        if source != "sdk/shinobi/vmsapi.c":
            raise ValueError(f"{source}: expected Shinobi's backup interface")
        copy = root / Path(source).name
        copy.write_bytes(Path(source).read_bytes())
        asm = compile_c(copy, Path("tools/shc-v5.1r03"),
                        flags=("-size", "-macsave=0", "-double=float", "-extra=a=0"),
                        includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        text = asm.read_text(encoding="latin-1")
        key = "_buExecServer:"
        if text.count(key) != 1:
            raise ValueError("expected the backup server entry after initialization")
        head, tail = text.split(key)
        body = key + tail
        directive = r"(?m)^[ \t]*\.(EXPORT|IMPORT)[ \t]+(\w+)[ \t]*\n"
        present = set(re.findall(r"(?m)^(\w+):", body))
        tokens = set(re.findall(r"\b\w+\b", re.sub(r";[^\n]*", "", body)))
        if tokens & (set(re.findall(r"(?m)^(\w+):", head)) - present):
            raise ValueError("backup server now refers to the omitted initialization")
        decl = "".join(f"          .{op:<10} {name}\n"
                       for op, name in re.findall(directive, head)
                       if name in (present if op == "EXPORT" else tokens))
        suffix = root / "backup_server.src"
        suffix.write_bytes((decl + "          .SECTION    P,CODE,ALIGN=4\n"
                            + body).encode("latin-1"))
        game = assemble_model_render(suffix)
    elif recipe in {"shinobi-vmsphys-r03-size", "shinobi-vmscmd-r03-size"}:
        expected = "vmsphys.c" if recipe == "shinobi-vmsphys-r03-size" else "vmscmd.c"
        if Path(source) != Path("sdk/shinobi") / expected:
            raise ValueError(f"{source}: expected Shinobi's backup filesystem source")
        copy = root / Path(source).name
        copy.write_bytes(Path(source).read_bytes())
        game = compile_c(copy, Path("tools/shc-v5.1r03"), asm=False,
                         flags=("-size", "-macsave=0", "-double=float", "-extra=a=0"),
                         includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
    elif recipe == "ninja-r03-camera-matrix":
        units = {"njRollCameraInterest.c", "njPointCamereInterest.c",
                 "njClearMatrix.c", "njDetMatrix.c", "njFarClipping.c",
                 "njNearClipping.c", "njGetPlaneNormal2.c", "njPalette.c", "njTexFile.c",
                 "njClipZ.c", "njCreateLight.c", "njDraw.c",
                 "njFraction.c", "njInitMatrix.c", "njInnerProduct.c",
                 "njLight.c", "njMirror.c", "njOuterProduct.c",
                 "njProjectScreen.c", "njRotateViewXAbsolute.c", "njRotateViewZAbsolute.c",
                 "njScalor2.c", "njSetPerspective.c", "njTan.c",
                 "njTranslateViewAbsolute.c"}
        sdk_source = Path(source)
        if sdk_source.parent != Path("sdk/ninja") or sdk_source.name not in units:
            raise ValueError(f"{source}: expected Ninja camera or matrix source")
        copy = root / sdk_source.name
        copy.write_bytes(sdk_source.read_bytes())
        asm = compile_c(copy, Path("tools/shc-v5.1r03"),
                        flags=("-size", "-macsave=0", "-double=float", "-extra=a=0"),
                        includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        game = assemble_model_render(asm)
    elif recipe == "ninja-r32-motion-angle-block":
        if source != "sdk/ninja/njMotLinkSrc.c":
            raise ValueError(f"{source}: expected Ninja's motion link source")
        part = entry.get("part")
        if type(part) is not int or part not in (1, 2):
            raise ValueError("unsupported native motion block")
        name, stop, pad = {
            1: ("link_blend_linear_angles", "link_blend_cubic_vector", False),
            2: ("link_blend_linear_angles_short", None, True),
        }[part]
        copy = root / Path(source).name
        copy.write_bytes(Path(source).read_bytes())
        asm = compile_c(copy, Path("tools/shc-v5.0r32"), asm=True,
                        flags=("-speed", "-macsave=0", "-double=float", "-extra=a=0"),
                        includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        patched = root / "motion_pools.src"
        proc = subprocess.run(["build/shckit", "apply", "-p", "drop-inline-align",
                               "-p", "align-pool", "-o", str(patched), str(asm)],
                              capture_output=True, text=True)
        if proc.returncode:
            raise ValueError(proc.stdout + proc.stderr)
        text = patched.read_bytes().decode("latin-1")
        functions = {m[2]: m for m in re.finditer(
            r"(?m)^([A-Za-z_]\w*):[ \t]*; function: (\w+)[^\n]*\n", text)}
        fun = functions[name]
        end = functions[stop].start() if stop else text.rfind("\n", fun.start(), text.index(
            ".SECTION    D", fun.end())) + 1
        body = text[fun.start():end]
        if not body or "\n          .SECTION" in body:
            raise ValueError("unexpected motion block extent")
        used = set(re.findall(r"\b\w+\b", re.sub(r";[^\n]*", "", body)))
        owned = set(re.findall(r"(?m)^(\w+):", body))
        if any(re.fullmatch(r"L\d+", label) for label in used - owned):
            raise ValueError("motion block refers to a separate literal pool")
        symbol = "_us_nj_motion_" + name
        body = re.sub(r"\b" + fun[1] + r"\b", symbol, body)
        declarations = "".join(m[0] for m in re.finditer(
            r"(?m)^[ \t]*\.IMPORT[ \t]+(\w+)[^\n]*\n", text) if m[1] in used)
        phase = root / "motion_block.src"
        phase.write_bytes((declarations + "          .EXPORT     " + symbol
                          + "\n          .SECTION    P,CODE,ALIGN=4\n"
                          + ("          .RES.W      1\n" if pad else "")
                          + body + "          .END\n").encode("latin-1"))
        game = assemble_model_render(phase)
    elif recipe == "ninja-r32-motion-step-zero":
        if source != "sdk/ninja/njMotLinkSrc.c" or entry.get("part") != 3:
            raise ValueError(f"{source}: expected Ninja motion link step zero")
        copy = root / Path(source).name
        copy.write_bytes(Path(source).read_bytes())
        asm = compile_c(copy, Path("tools/shc-v5.0r32"), asm=True,
                        flags=("-speed", "-macsave=0", "-double=float", "-extra=a=0"),
                        includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        patched = root / "motion_step_pools.src"
        proc = subprocess.run(["build/shckit", "apply", "-p", "drop-inline-align",
                               "-p", "align-pool", "-o", str(patched), str(asm)],
                              capture_output=True, text=True)
        if proc.returncode:
            raise ValueError(proc.stdout + proc.stderr)
        text = patched.read_bytes().decode("latin-1")
        functions = {m[2]: m for m in re.finditer(
            r"(?m)^([A-Za-z_]\w*):[ \t]*; function: (\w+)[^\n]*\n", text)}
        f0 = functions["link_motion_node_step_0"]
        f1 = functions["link_motion_node_step_1"]
        body = re.sub(r"(?m)^\s*;[^\n]*\n", "", text[f0.start():f1.start()])
        rx = re.compile(r"(?m)^(\w+):[ \t]*\r?\n"
                        r"[ \t]*\.RES\.W[ \t]+1[ \t]*\r?\n"
                        r"((?:[ \t]*\.DATA\.L[^\n]*\n)+)")
        reads = {
            "__nj_mot_current_data_": (2, 4, "LIT0", 0),
            "__nj_motion_translate_data_": (38, 6, "LIT1", 0),
            "__nj_motion_rotate_data_": (42, 24, "LIT1", 4),
            "__nj_motion_scale_data_": (46, 42, "LIT1", 8),
        }
        lines = body.splitlines()
        p = entry["sections"]["P"][0]
        pool = None
        found = set()
        for i, line in enumerate(lines[1:], 1):
            if not line.strip():
                raise ValueError("unexpected motion step zero instruction spacing")
            if not (load := re.fullmatch(r"[ \t]*MOV\.L[ \t]+(L\d+)\+(\d+),R(\d+)"
                                          r"[ \t]*;[ \t]*(_\w+)[ \t]*", line)):
                continue
            label, off, reg, name = load.groups()
            old, delta, section, index = reads[name]
            if old != int(off) or delta != (i - 1) * 2 or name in found:
                raise ValueError("motion step zero load site changed")
            if pool is None:
                pool = next((x for x in rx.finditer(text) if x[1] == label), None)
            if pool is None or pool[1] != label:
                raise ValueError("motion step zero literal pool changed")
            declarations = re.findall(r"(?m)^\s*\.DATA\.L[ \t]+([^\r\n]+)", pool[2])
            if declarations[(old - 2) // 4].strip() != name:
                raise ValueError("motion step zero literal symbol changed")
            target = entry["sections"][section][0] + index
            distance = target - (((p + delta) & ~3) + 4)
            if not 0 <= distance <= 1020 or distance % 4:
                raise ValueError("motion step zero pool is out of range")
            lines[i] = f"          MOV.L       @({distance},PC),R{reg}"
            found.add(name)
        if found != reads.keys() or (len(lines) - 1) * 2 != entry["sections"]["P"][1]:
            raise ValueError("motion step zero instruction count changed")
        symbol = "_us_nj_motion_link_motion_node_step_0"
        lines[0] = symbol + ":"
        phase = root / "motion_step_zero.src"
        header = "".join("          .IMPORT     " + name + "\n" for name in reads)
        header += ("          .EXPORT     " + symbol + "\n"
                   "          .SECTION    P,CODE,ALIGN=4\n")
        literals = "".join("          .SECTION    " + section + ",DATA,ALIGN=4\n"
                           + "".join("          .DATA.L     " + name + "\n"
                                     for name, (_, _, sec, _) in reads.items() if sec == section)
                           for section in ("LIT0", "LIT1"))
        phase.write_bytes((header + "\n".join(lines) + "\n" + literals
                           + "          .END\n").encode("latin-1"))
        game = assemble_model_render(phase)
    elif recipe == "ninja-r03-line2d-native":
        if source != "sdk/ninja/njDrawLine2D.c":
            raise ValueError(f"{source}: expected Ninja's 2D line source")
        copy = root / Path(source).name
        copy.write_bytes(Path(source).read_bytes())
        asm = compile_c(copy, Path("tools/shc-v5.1r03"),
                        flags=("-double=float", "-size", "-macsave=0", "-extra=a=400"),
                        includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        text = asm.read_bytes().decode("latin-1")
        # Both strip loops have scheduling NOPs between an ordinary MOV
        # and CMP/PZ, not in a branch delay slot. US omits both. Reassemble
        # so the dispatch pointers and every relocation adjust from source.
        pattern = (r"(?m)^(L(?:960|964):[^\n]*\n[ \t]*MOV[ \t]+R1[34],R0[^\n]*\n)"
                   r"[ \t]*NOP[ \t]*\r?\n(?=[ \t]*CMP/PZ[ \t]+R0)")
        text, changed = re.subn(pattern, r"\1", text)
        if changed != 2:
            raise ValueError("Ninja 2D line strip scheduling changed")
        native = root / "line2d_native.src"
        native.write_bytes(text.encode("latin-1"))
        game = assemble_model_render(native)
    elif recipe in {"ninja-r03-native-400", "ninja-r03-native-0"}:
        sdk_source = Path(source)
        if sdk_source.parent != Path("sdk/ninja") or (sdk_source.name != "dummy.c" and not re.fullmatch(r"nj[A-Za-z0-9_]+\.c", sdk_source.name)):
            raise ValueError(f"{source}: expected Ninja rendering or geometry source")
        copy = root / sdk_source.name
        copy.write_bytes(sdk_source.read_bytes())
        native_fog = entry.get("native_fog_registers", False)
        game = compile_c(copy, Path("tools/shc-v5.1r03"), asm=native_fog,
                         flags=("-double=float", "-size", "-macsave=0", "-extra=a=0" if recipe.endswith("-0") else "-extra=a=400"),
                         includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        if native_fog:
            if sdk_source.name != "njGenerateFogTable3.c" or recipe != "ninja-r03-native-0":
                raise ValueError("unexpected Ninja fog profile")
            text = game.read_text(encoding="latin-1")
            # SHC gives frexp a full word at SP. The other local is at SP+4,
            # and the exponent adjustments are deliberately byte accesses.
            # The US profile permutes the integer 1 and nibble-mask registers
            # throughout the reciprocal and interpolation loops.
            stack = r"(?m)^[ \t]+ADD[ \t]+#-8,R15[ \t]*$"
            exponent = (r"(?m)^[ \t]+MOV[ \t]+R15,R4\n"
                        r"[ \t]+JSR[ \t]+@R3\n"
                        r"[ \t]+FMOV\.S[ \t]+FR15,FR4")
            if not re.search(stack, text) or not re.search(exponent, text):
                raise ValueError("unexpected Ninja fog exponent stack layout")
            rewrites = (
                (r"^([ \t]+MOV[ \t]+)#1,R5[ \t]*$", r"\g<1>#15,R5", 1),
                (r"^([ \t]+MOV[ \t]+)#15,R4[ \t]*$", r"\g<1>#1,R4", 1),
                (r"^([ \t]+MOV[ \t]+)R5,R1[ \t]*$", r"\g<1>R4,R1", 4),
                (r"^([ \t]+AND[ \t]+)R4,R3[ \t]*$", r"\g<1>R5,R3", 4),
                # Materialize the two compiler-reserved pool alignment words.
                (r"^[ \t]+\.RES\.W[ \t]+1[ \t]*$", "          .DATA.W     H'0000", 2),
            )
            for pattern, replacement, n in rewrites:
                text, count = re.subn(pattern, replacement, text, flags=re.M)
                if count != n:
                    raise ValueError("unexpected Ninja fog arithmetic scheduling")
            fog = root / "fog_native.src"
            fog.write_bytes(text.encode("latin-1"))
            game = assemble_model_render(fog)
    elif recipe in EXTRA_SDK_ROUTES:
        game = build_extra_sdk(root, source, recipe,
                               entry.get("native_header_emitters", False),
                               entry.get("native_create_global_parameter", False),
                               entry.get("native_convert_uv_tail", False),
                               entry.get("native_ninja_control_schedule", False))
    elif recipe in {"ninja-r03-km-pointer-prefix", "ninja-r03-km-parameter-headers", "ninja-r03-km-texture-number", "ninja-r03-km-cached-texture", "ninja-r03-km-intensity-headers", "ninja-r03-km-color-modes", "ninja-r03-km-tail-setters"}:
        if source != "sdk/ninja/njkm.c":
            raise ValueError(f"{source}: expected Ninja's Kamui vertex buffer routines")
        copy = root / Path(source).name
        copy.write_bytes(Path(source).read_bytes())
        asm = copy.with_suffix(".src")
        kit = Path("tools/shc-v5.1r03")
        cmd = [*filter(None, [link.WIBO]), str(kit / "shc.exe"), copy.as_posix(),
               f"-objectfile={asm.as_posix()}", "-code=asmcode", "-cpu=sh4", "-endian=little",
               "-define=DREAMCAST,SA_US", "-double=float", "-size", "-macsave=0", "-extra=a=0"]
        env = dict(os.environ, SHC_LIB=kit.as_posix(), SHC_TMP=root.as_posix(),
                   SHC_INC="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        proc = subprocess.run(cmd, env=env, capture_output=True, text=True, errors="replace")
        if proc.returncode or not asm.is_file():
            raise ValueError(f"{source}: Ninja vertex compile failed: {proc.stdout}{proc.stderr}")
        text = asm.read_bytes().decode("latin-1")
        if recipe == "ninja-r03-km-tail-setters":
            path = root / "km_tail_setters.src"
            path.write_bytes(native_km_parameter_tail(text, entry["sections"]).encode("latin-1"))
            game = assemble_model_render(path)
        elif recipe == "ninja-r03-km-color-modes":
            path = root / "km_color_modes.src"
            path.write_bytes(native_km_color_modes(text, entry["sections"]).encode("latin-1"))
            game = assemble_model_render(path)
        elif recipe == "ninja-r03-km-intensity-headers":
            path = root / "km_intensity_headers.src"
            path.write_bytes(native_intensity_vertex_headers(text, entry["sections"]).encode("latin-1"))
            game = assemble_model_render(path)
        elif recipe == "ninja-r03-km-cached-texture":
            path = root / "km_cached_texture.src"
            path.write_bytes(native_vertex_cached_texture(text, entry["sections"]).encode("latin-1"))
            game = assemble_model_render(path)
        elif recipe == "ninja-r03-km-texture-number":
            path = root / "km_texture_number.src"
            path.write_bytes(native_vertex_texture_number(text, entry["sections"]).encode("latin-1"))
            game = assemble_model_render(path)
        elif recipe == "ninja-r03-km-parameter-headers":
            path = root / "km_parameter_headers.src"
            path.write_bytes(native_vertex_parameter_headers(text, entry["sections"]).encode("latin-1"))
            game = assemble_model_render(path)
        else:
            names = ("_njGetkmPointer", "_njSetkmPointer", "_njStartVertexNonTexOpaque")
            lo = text.index("\n" + names[0] + ":") + 1
            hi = text.index("\n_njStartVertexNonTexTrans:", lo) + 1
            body = text[lo:hi]
            active = re.sub(r";[^\n]*", "", body)
            imports = sorted(set(re.findall(r"\b_\w+\b", active)) - set(names))
            prefix = "".join(f"          .EXPORT {name}\n" for name in names)
            prefix += "".join(f"          .IMPORT {name}\n" for name in imports)
            path = root / "km_native_pointer_prefix.src"
            path.write_bytes((prefix + "          .SECTION P,CODE,ALIGN=4\n" + body
                              + "          .END\n").encode("latin-1"))
            game = assemble_model_render(path)
    elif recipe == "ninja-r03-lights-native-tail":
        if source != "sdk/ninja/njLtSrcs.c":
            raise ValueError(f"{source}: expected Ninja's light source library")
        rows = (("_njCalcLightMaterials", "_njCheckLightMaterials", True),
                ("_njCheckLightMaterials", "_njSetQueue", False),
                ("_njSetQueue", "          .SECTION    DSG,", False),
                ("_njCalculateLightsRGBPackedVertex", "_njCheckLightMaterials", False))
        part = entry["part"] - 2
        if part not in range(len(rows)):
            raise ValueError(f"{source}: unexpected lighting function part")
        name, following, halfword = rows[part]
        copy = root / Path(source).name
        contents = Path(source).read_bytes()
        if part == 1:
            # Keep the terminal no-op case after the three nonzero cases to
            # preserve the US compiler's switch comparison order.
            begin = contents.index(b"void njCheckLightMaterials(Int flags)\n{")
            end = contents.index(b"\nvoid njSetQueue(void)", begin)
            func = contents[begin:end]
            first = b"    case 0:\n        break;\n"
            if func.count(first) != 1 or not func.endswith(b"    }\n}\n"):
                raise ValueError("Ninja light check switch changed")
            contents = contents[:begin] + func.replace(first, b"")[:-8] + first + func[-8:] + contents[end:]
        copy.write_bytes(contents)
        asm = root / "njLtSrcs.src"
        kit = Path("tools/shc-v5.1r03")
        cmd = [*filter(None, [link.WIBO]), str(kit / "shc.exe"), copy.as_posix(),
               f"-objectfile={asm.as_posix()}", "-code=asmcode", "-cpu=sh4", "-endian=little",
               "-define=DREAMCAST,SA_US", "-double=float", "-size", "-macsave=0", "-extra=a=0",
               "-section=p=PSG,c=CSG,d=DSG,b=BSG"]
        env = dict(os.environ, SHC_LIB=kit.as_posix(), SHC_TMP=root.as_posix(), SHC_INC="sdk/include,src")
        proc = subprocess.run(cmd, env=env, capture_output=True, text=True, errors="replace")
        log = proc.stdout + proc.stderr
        if proc.returncode or re.search(r" \([EF]\) ", log) or not asm.is_file():
            raise ValueError(f"{source}: Ninja R03 assembly failed: {log}")
        text = asm.read_bytes().decode("latin-1")
        start = text.index("\n" + name + ":") + 1
        stop = text.index("\n" + following, start) + 1
        body = text[start:stop]
        code = re.sub(r";[^\n]*", "", body)
        owned = set(re.findall(r"(?m)^(\w+):", code))
        outside = set(re.findall(r"\bL\d+\b", code)) - owned
        if part == 3:
            boundary = body.index("\n_njSetLightQueue:") + 1
            body = native_lighting_packed_vertex(body[:boundary].replace("\r\n", "\n")) + body[boundary:]
            # Native pools immediately follow the delay slots, without the
            # redundant reserved words. Resolve callback references from the
            # same source's verified R10 light routines.
            first = (r"(?m)^(L1101:[^\n]*\n[ \t]*\.DATA\.W[^\n]*\n)"
                     r"[ \t]*\.RES\.W[ \t]+1[ \t]*\r?\n")
            body, changes = re.subn(first, r"\1", body)
            if changes != 1:
                raise ValueError("Ninja light queue literal pool changed")
            body, changes = re.subn(r"\bL1101\+(\d+)\b",
                                    lambda m: "L1101+" + str(int(m[1]) - 2), body)
            if changes != 8:
                raise ValueError("Ninja light queue literal callers changed")
            order = (r"(?m)^([ \t]*\.DATA\.W[ \t]+H'00C5[^\n]*\n)"
                     r"([ \t]*\.DATA\.W[ \t]+H'00E0[^\n]*\n)")
            body, changes = re.subn(order, r"\2\1", body)
            if changes != 1:
                raise ValueError("Ninja light distance literal order changed")
            pool = "L1127:"
            if body.count(pool) != 1:
                raise ValueError("Ninja RGB dispatch table changed")
            body = body.replace("\n" + pool, "\n          .ALIGN      4\n" + pool)
            code = re.sub(r";[^\n]*", "", body)
            owned = set(re.findall(r"(?m)^(\w+):", code))
            outside = set(re.findall(r"\bL\d+\b", code)) - owned
            for label in sorted(outside):
                target = re.search(r"(?m)^" + label + r":[ \t]*; function: (lt_\w+)", text)
                if not target:
                    raise ValueError(f"{source}: {label} is not a named light function")
                body = re.sub(r"\b" + label + r"\b", "_lighting_us_" + target[1], body)
            outside = set()
            code = re.sub(r";[^\n]*", "", body)
        if part == 0 and len(outside) == 1:
            # This callback is the light module's first source routine. The
            # renderer's native literal pool independently anchors its address.
            label = outside.pop()
            body = re.sub(r"\b" + label + r"\b", "_light_material_callback", body)
            code = re.sub(r";[^\n]*", "", body)
        if outside:
            raise ValueError(f"{source}: unexpected local references in {name}: {outside}")
        imported = set(re.findall(r"\b_\w+\b", code)) - owned
        entries = [name] + (["_njSetLightQueue", "_njGetLightDistance", "_njCalcLightMaterials"] if part == 3 else [])
        header = "".join(f"          .EXPORT     {sym}\n" for sym in entries) + "".join(
            f"          .IMPORT     {sym}\n" for sym in sorted(imported))
        native = root / "light_native_tail.src"
        native.write_bytes((header + "          .SECTION    P,CODE,ALIGN=4\n"
                            + ("          .RES.W      1\n" if halfword else "") + body
                            + "          .END\n").encode("latin-1"))
        game = assemble_model_render(native)

    elif recipe in {"ninja-r10-lights", "ninja-r10-lights-prefix", "ninja-r10-lights-trim", "ninja-r10-lights-trim-native"}:
        if source != "sdk/ninja/njLtSrcs.c":
            raise ValueError(f"{source}: expected Ninja's light source library")
        copy = root / Path(source).name
        copy.write_bytes(Path(source).read_bytes())
        kit = Path("tools/shc-v5.0r10")
        asm = copy.with_suffix(".src")
        cmd = [*filter(None, [link.WIBO]), str(kit / "shc.exe"), copy.as_posix(),
               f"-objectfile={asm.as_posix()}", "-code=asmcode", "-cpu=sh4", "-endian=little",
               "-define=DREAMCAST,SA_US", "-double=float", "-size", "-macsave=0", "-extra=a=400",
               "-section=p=PSG,c=CSG,d=DSG,b=BSG"]
        env = dict(os.environ, SHC_LIB=kit.as_posix(), SHC_TMP=root.as_posix(), SHC_INC="sdk/include,src")
        proc = subprocess.run(cmd, env=env, capture_output=True, text=True, errors="replace")
        log = proc.stdout + proc.stderr
        if proc.returncode or re.search(r" \([EF]\) ", log) or not asm.is_file():
            raise ValueError(f"{source}: Ninja R10 assembly failed: {log}")
        if recipe in {"ninja-r10-lights-prefix", "ninja-r10-lights-trim", "ninja-r10-lights-trim-native"}:
            # The terminal function uses a different US phase. The retained
            # R10 prefix has no references to it and occupies its own native space.
            text = asm.read_bytes().decode("latin-1")
            label = "_njSetQueue:"
            if text.count(label) != 1:
                raise ValueError("Ninja lighting terminal routine moved")
            a = text.index(label)
            z = text.index("          .SECTION    DSG,", a)
            text, changes = re.subn(r"(?m)^[ \t]*\.EXPORT[ \t]+_njSetQueue[ \t]*\r?\n",
                                    "", text[:a] + text[z:])
            if changes != 1 or "_njSetQueue" in text:
                raise ValueError("Ninja lighting prefix still depends on its terminal routine")
            if recipe in {"ninja-r10-lights-trim", "ninja-r10-lights-trim-native"}:
                labels = ("_njSetLightQueue", "_njGetLightDistance",
                          "_njCalcLightMaterials", "_njCheckLightMaterials")
                native_prefix = recipe == "ninja-r10-lights-trim-native"
                if native_prefix:
                    vertex = "_njCalculateLightsRGBPackedVertex"
                    cut = text.index(vertex + ":")
                    storage = text.index("          .SECTION    DSG,", cut)
                    text = text[:cut] + text[storage:]
                    labels += (vertex,)
                else:
                    cut = text.index(labels[1] + ":")
                    storage = text.index("          .SECTION    DSG,", cut)
                    pool = re.search(r"(?ms)^L1120:[^\n]*\n"
                                     r"(?:[ \t]+\.DATA\.[WL][^\n]*\n)+", text)
                    if not pool or not cut < pool.start() < storage:
                        raise ValueError("Ninja light queue pool boundaries changed")
                    text = (text[:cut] + "          .ALIGN      4\n          .RES.W      1\n"
                            + pool[0] + text[storage:])
                for sym in labels:
                    text, changes = re.subn(r"(?m)^[ \t]*\.EXPORT[ \t]+"
                                            + sym + r"[ \t]*\r?\n", "", text)
                    if changes != 1:
                        raise ValueError(f"{source}: expected one declaration for {sym}")
            if entry.get("native_rgb_helpers", False):
                if recipe != "ninja-r10-lights-trim-native":
                    raise ValueError("Color helpers are only for the native Ninja lighting prefix")
                text = native_rgb_helpers(text)
            out = root / "lighting_prefix.src"
            out.write_bytes(text.encode("latin-1"))
            asm = out
        game = assemble(asm, "-sjis", "-private")
    elif recipe == "ninja-r04-polygon":
        if source != "sdk/ninja/njDrawPolygon2D.c":
            raise ValueError(f"{source}: expected Ninja's polygon drawing source")
        copy = root / Path(source).name
        copy.write_bytes(Path(source).read_bytes())
        game = compile_c(copy, Path("tools/shc-v5.1r04"), asm=False,
                         flags=("-double=float", "-size", "-macsave=0", "-extra=a=0"),
                         includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
    elif recipe in {"kamui-r03", "kamui-r31"}:
        sdk_source = Path(source)
        r31 = recipe == "kamui-r31"
        supported = ({"kmcalbac_kamui_lib.c", "kmglobal_kamui_lib.c",
                      "tactrl_kamui_lib.c", "video_kamui_lib.c", "kmimem_kamui_lib.c",
                      "kmdevice_kamui_lib.c"} if r31 else
                     {"bgplane_kamui_lib.c", "inifile_kamui_lib.c", "kmvtxlst_kamui_lib.c"})
        if sdk_source.parent != Path("sdk/ninja") or sdk_source.name not in supported:
            raise ValueError(f"{source}: expected a verified Kamui library source")
        copy = root / sdk_source.name
        copy.write_bytes(sdk_source.read_bytes())
        compiler = Path("tools/shc-v5.0r31") if r31 else Path("tools/shc-v5.1r03")
        game = compile_c(copy, compiler, asm=False,
                         flags=("-speed", "-macsave=0", "-extra=a=1800"),
                         includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        if sdk_source.name == "kmdevice_kamui_lib.c":
            game = align_kamui_device_constants(game)
    elif recipe == "ninja-unit-matrix":
        if source != "sdk/ninja/njGlobal.c":
            raise ValueError(f"{source}: expected Ninja's global definitions")
        match = re.search(r"(?ms)^[ \t]*\.SECTION\s+DSG32,DATA,ALIGN=32[^\n]*\n"
                          r"([ \t]*\.ALIGN[ \t]+32[ \t]*\n__unit_matrix_:\n(?:[ \t]*\.FDATA\.S[^\n]*\n){4})",
                          Path(source).read_text())
        if match is None:
            raise ValueError("Ninja identity matrix declaration changed")
        assembly = root / "njunit.src"
        assembly.write_bytes(("        .EXPORT     __unit_matrix_\n"
                              "        .SECTION    DSG32,DATA,ALIGN=32\n"
                              + match[1] + "        .END\n").encode())
        game = assemble(assembly)
    elif recipe == "ninja-global-declarations":
        if source != "sdk/ninja/njGlobal.c":
            raise ValueError(f"{source}: expected Ninja global declarations")
        names = entry["variables"]
        if not names or len(set(names)) != len(names) or any(not re.fullmatch(r"__\w+", n) for n in names):
            raise ValueError("invalid Ninja global declaration inventory")
        text = Path(source).read_text()
        lines = ["#include <kamui.h>", "#include <sg_xpt.h>", "#include <njtypes.h>"]
        for i, export in enumerate(names):
            name = re.escape(export[1:])
            choices = re.findall(r"(?m)^[^#\n;{}]+\b" + name
                                 + r"\b\s*(?:\[[^\n\]]+\]\s*)*(?:=\s*[^\n{};]+)?;", text)
            if len(choices) != 1:
                choices = re.findall(r"(?m)^[^#\n;{}]+\(\*" + name
                                     + r"(?:\[[^\n\]]+\])?\)\([^\n]+?\);", text)
            if len(choices) != 1:
                raise ValueError(f"{source}: could not isolate declaration {export}")
            declaration = choices[0]
            if export in entry.get("initialize_null", ()):
                if export != "__nj_rotate_func_":
                    raise ValueError(f"{source}: unexpected initialized US callback")
                declaration = declaration.removesuffix(";") + " = 0;"
            lines += [f"#pragma section U{i}", declaration]
        unit = root / "njvars.c"
        unit.write_bytes(("\n".join(lines) + "\n").encode())
        game = compile_c(unit, Path("tools/shc-v5.1r03"), asm=False)
    elif recipe == "ninja-function-range":
        sdk_source = Path(source)
        first, last = entry["function_range"]
        kits = {"r32": link.R32, "r26": Path("tools/shc-v5.0r26"), "r03": Path("tools/shc-v5.1r03")}
        mode = spec["optimization"]
        if sdk_source.parent != Path("sdk/ninja") or sdk_source.suffix != ".c" or mode not in {"size", "speed"}:
            raise ValueError(f"{source}: invalid Ninja function range recipe")
        text = sdk_source.read_text()
        if entry.get("file_preamble"):
            # static functions count too, and the range keeps the file's types
            methods = list(re.finditer(
                r"(?ms)^(?:static\s+)?(?:struct\s+)?(\w+)\s*\**\s*(\w+)\([^;{}]*\)\s*\{.*?^\}", text))
        else:
            methods = list(re.finditer(r"(?ms)^(\w+)\s+(\w+)\([^;{}]*\)\s*\{.*?^\}", text))
        starts = [m for m in methods if m[2] == first]
        ends = [m for m in methods if m[2] == last]
        if len(starts) != 1 or len(ends) != 1 or starts[0].start() > ends[0].start():
            raise ValueError(f"{source}: function range is missing or ambiguous")
        if entry.get("file_preamble"):
            inside = {m[2] for m in methods if starts[0].start() <= m.start() <= ends[0].start()}
            preamble = range_file_preamble(text[:methods[0].start()], inside,
                                           entry["file_preamble"] == "static")
        else:
            # a .inc include fills a table's initializer, not the preamble
            preamble = "\n".join(re.findall(r"(?m)^#(?:include(?![^\n]*\.inc\")|define)\s+[^\n]+",
                                             text[:methods[0].start()]))
        # file-scope statics the range uses, declared extern and placed
        # through the imports at their US addresses
        for line in entry.get("declarations", []):
            if not (re.fullmatch(r"extern [A-Za-z_][\w ]*\*?\s*\w+(\[\d+\])?;", line)
                    or re.fullmatch(r"extern void (\(\*\w+\)\(void\)|\w+\([\w *,]*\));", line)):
                raise ValueError(f"{source}: unexpected range declaration {line!r}")
            preamble += "\n" + line
        unit = root / (first + ".c")
        unit.write_bytes((preamble + "\n" + text[starts[0].start():ends[0].end()] + "\n").encode())
        extra = spec.get("extra_flags", [])
        if any(not re.fullmatch(r"-extra=a=\d+|-macsave=0", f) for f in extra):
            raise ValueError(f"{source}: unexpected Ninja function range flags")
        game = compile_c(unit, kits[spec["compiler"]], asm=False, flags=("-" + mode, *extra))
    elif recipe == "sdk-asm-routine-range":
        # a run of functions cut from SHC's assembly of the whole file, so
        # each one compiles as it does there: calls to the file's static
        # functions outside the run and the shared addressing of its statics
        # stay as the file has them. the run keeps the data sections named
        # in tables, and imports what it calls outside itself
        sdk_source = Path(source)
        kits = {"r03": Path("tools/shc-v5.1r03"), "r31": Path("tools/shc-v5.0r31"),
                "r32": link.R32}
        flags = tuple(entry["flags"])
        # US-exclusive Shinobi C, and US builds of parts of SDK files, live
        # under the version, where the JP Makefile's discovery of sdk/
        # doesn't find them
        if (sdk_source.parent not in (Path("sdk/ninja"), Path("sdk/shinobi"), Path("sdk/sofdec"), Path("versions/us/ninja"), Path("versions/us/shinobi")) or sdk_source.suffix != ".c"
                or any(not re.fullmatch(r"-speed|-size|-macsave=0|-noloop|-double=float|-extra=a=\d+", f)
                       for f in flags)):
            raise ValueError(f"{source}: invalid routine range recipe")
        copy = root / sdk_source.name
        code = sdk_source.read_bytes()
        includes = "sdk/include,sdk,src,build/gen/sdk,build/gen/src"
        if entry.get("header") == "gdfs-us":
            # the US GD file work keeps now_work ahead of f_svr, as in
            # shinobi-r03-gdfs-main
            header = Path("sdk/shinobi/gdfs.h").read_text()
            pattern = r"(?m)^(    volatile Bool f_svr;[^\n]*\n)(    volatile GDFS now_work;[^\n]*\n)"
            header, count = re.subn(pattern, r"\2\1", header)
            if count != 1 or code.count(b'"shinobi/gdfs.h"') != 1:
                raise ValueError(f"{source}: GD file work layout changed")
            code = code.replace(b'"shinobi/gdfs.h"', b'"gdfs_for_us.h"')
            (root / "gdfs_for_us.h").write_text(header, newline="\n")
            includes = f"{root.as_posix()}," + includes
        elif "header" in entry:
            raise ValueError(f"{source}: unknown routine range header")
        copy.write_bytes(code)
        asm = compile_c(copy, kits[spec["compiler"]], flags=flags, includes=includes)
        text = asm.read_text(encoding="latin-1")
        functions = list(re.finditer(r"(?m)^(\w+):[ \t]*; function: (\w+)[^\n]*$", text))
        names = [m[2] for m in functions]
        first, last = entry["function_range"]
        if names.count(first) != 1 or names.count(last) != 1 or names.index(first) > names.index(last):
            raise ValueError(f"{source}: routine range is missing or ambiguous")
        i, j = names.index(first), names.index(last)
        start = functions[i].start()
        stop = re.compile(r"(?m)^[ \t]*\.(?:SECTION|END)\b")
        end = stop.search(text, functions[j].start()).start()
        if j + 1 < len(functions):
            end = min(end, functions[j + 1].start())
        code = text[start:end]
        # an alignment before the next function belongs to it
        code = re.sub(r"(?m)^[ \t]*\.ALIGN[ \t]+\d+[ \t]*\n\Z", "", code)
        header = re.search(r"(?m)^[ \t]*\.SECTION[ \t]+P,CODE,[^\n]*\n", text[:start])
        if header is None:
            raise ValueError(f"{source}: routine range outside section P")
        tables = select_sdk_tables(text, tuple(entry.get("tables", ())))
        tables = tables[:tables.rindex("          .END")]
        # R31 and R32 declare data ALIGN=8 under -fpu=single; a table the
        # US placed on a word boundary only, as kmframe's constants, says 4
        def word_aligned(m):
            place = entry["sections"].get(m[2])
            return m[1] + ("4" if place and place[0] % 8 else "8")
        tables = re.sub(r"(?m)^([ \t]*\.SECTION[ \t]+(\w+),DATA,ALIGN=)8\b", word_aligned, tables)
        # static functions outside the run, and statics in a data section it
        # doesn't keep, which the file names by label
        statics = {m[1]: m[2] for m in functions if not m[1].startswith("_")}
        statics.update(re.findall(r"(?m)^(L\d+):[ \t]*; static: (\w+)", text))
        kept = {m[1] for m in functions[i:j + 1]} | set(re.findall(r"(?m)^(\w+):", tables))
        def rename(m):
            label = m[0]
            if label in statics and label not in kept:
                return "_" + statics[label]
            return label
        code = re.sub(r"\bL\d+\b", rename, code)
        body = code + "\n" + tables
        defined = set(re.findall(r"(?m)^(\w+):", body))
        used = set(re.findall(r"\b[_A-Za-z]\w*\b", re.sub(r";[^\n]*", "", code)))
        locals_missing = {u for u in used if re.fullmatch(r"L\d+", u)} - defined
        if locals_missing:
            raise ValueError(f"{source}: routine range uses outside labels {sorted(locals_missing)}")
        exported = set(re.findall(r"(?m)^[ \t]*\.EXPORT[ \t]+(\w+)", text))
        declared = re.findall(r"(?m)^[ \t]*\.(?:EXPORT|IMPORT)[ \t]+(\w+)", tables)
        lines = [f"          .EXPORT     {n}\n" for n in sorted(exported & defined - set(declared))]
        lines += [f"          .IMPORT     {n}\n" for n in sorted(
            u for u in used if u.startswith("_") and u not in defined and u not in declared)]
        out = root / (first + "_routines.src")
        out.write_bytes(("".join(lines) + header[0] + body + "          .END\n").encode("latin-1"))
        shc_code_alignment(out, entry["sections"]["P"][0] % 32)
        # the run starts where the file's section put it, not on the
        # section's alignment, which the pads now stand for
        text = out.read_text(encoding="latin-1")
        text = text.replace(header[0], re.sub(r"ALIGN=\d+", "ALIGN=4", header[0]), 1)
        out.write_text(text, encoding="latin-1")
        game = assemble_model_render(out)
    elif recipe == "kamui-r31-native-bmp-helpers":
        if source != "sdk/ninja/kmutil_workaround_for_sh_lnk.c":
            raise ValueError(f"{source}: expected Kamui framebuffer conversions")
        copy = root / Path(source).name
        copy.write_bytes(Path(source).read_bytes())
        asm = compile_c(copy, Path("tools/shc-v5.0r31"),
                        flags=("-speed", "-macsave=0", "-double=float", "-extra=a=1800"),
                        includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        text = asm.read_text(encoding="latin-1")
        # These emitted helpers share pools, but the public callers belong to
        # different release phases. Keep their labels local until placed.
        text, count = re.subn(r"(?m)^[ \t]*\.EXPORT[^\n]*\n", "", text)
        text, aligned = re.subn(r"(?m)^([ \t]*\.SECTION[ \t]+D,DATA,ALIGN=)8([ \t]*)$",
                                r"\g<1>4\2", text)
        if count != 5 or aligned != 1:
            raise ValueError("Kamui conversion exports or data alignment changed")
        out = root / "bmp_helpers.src"
        out.write_bytes(text.encode("latin-1"))
        game = assemble_model_render(out)
    elif recipe == "kamui-r31-framebuffer-lists":
        if source != "sdk/ninja/fballoc_kamui_lib.c":
            raise ValueError(f"{source}: expected Kamui framebuffer allocator")
        copy = root / Path(source).name
        copy.write_bytes(Path(source).read_bytes())
        asm = compile_c(copy, Path("tools/shc-v5.0r31"),
                        flags=("-speed", "-macsave=0", "-double=float", "-extra=a=1800"),
                        includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        text = asm.read_text(encoding="latin-1")
        functions = list(re.finditer(r"(?m)^(\w+):[ \t]*; function: (\w+)[^\n]*$", text))
        def routine(name):
            i = next(i for i, m in enumerate(functions) if m[2] == name)
            return text[functions[i].start():functions[i+1].start()]
        # the file's data and the list routines before fb_move come with
        # kmiFBreset's run, an sdk-asm-routine-range entry
        labels = {m[1]: m[2] for m in functions}
        def outside(name):
            # fb_list_sort's calls of the list routines, now in that run
            body = routine(name)
            for label in ("fb_list_insert", "fb_list_remove"):
                own = next(k for k, v in labels.items() if v == label)
                body = re.sub(rf"\b{own}\b", "_" + label, body)
            return body
        tables = "          .IMPORT     _fb_list_insert\n          .IMPORT     _fb_list_remove\n"
        code = ("          .SECTION    FBSORT,CODE,ALIGN=32\n" + outside("fb_list_sort")
                + "          .SECTION    FBVQ,CODE,ALIGN=32\n          .RES.W 12\n"
                + routine("fb_vq_remove"))
        out = root / "framebuffer_lists.src"
        out.write_bytes((tables + code + "          .END\n").encode("latin-1"))
        game = assemble_model_render(out)
    elif recipe in {"kamui-r31-surface-flip", "kamui-r31-vtx-all"}:
        modes = {
            "kamui-r31-surface-flip": ("kmsurfac", "_kmiReqRestOfDMA", "L486",
                                      ("L882", "L408", "L410")),
            "kamui-r31-vtx-all": ("kmvtxbuf", "_kmChangeLatencyModel",
                                 "_kmSetSystemConfiguration", ("L1010",)),
        }
        lib, first, after, data = modes[recipe]
        if source != f"sdk/ninja/{lib}_kamui_lib.c":
            raise ValueError(f"{source}: wrong Kamui render library for {recipe}")
        copy = root / Path(source).name
        copy.write_bytes(Path(source).read_bytes())
        asm = compile_c(copy, Path("tools/shc-v5.0r31"),
                        flags=("-speed", "-macsave=0", "-double=float", "-extra=a=1800"),
                        includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        text = asm.read_text(encoding="latin-1")
        start = text.index(first + ":")
        stop = text.index(after + ":", start)
        body = text[start:stop]
        new = []
        for label in data:
            at = re.search(rf"(?m)^{label}:[^\n]*\n", text)
            if at is None:
                raise ValueError(f"{source}: missing Kamui compiler label {label}")
            if label == "L882":
                finish = text.index("          .ALIGN      32", at.end())
                parts = ("POOL", "SurfFlipPool", text[at.end():finish])
            elif label == "L1010":
                words = text[at.end():].splitlines(keepends=True)[:12]
                if len(words) != 12 or not all(".DATA.L" in row for row in words):
                    raise ValueError("Kamui vertex control pool changed")
                parts = ("POOL", "VertexControlPool", "".join(words))
            elif lib == "kmsurfac" and label == "L408":
                finish = text.index("          .SECTION    C,DATA,ALIGN=8", at.end())
                block = text[at.end():finish].replace("L409:", "SurfRenderDirect:")
                parts = ("SURFD", "SurfVertexBank", block)
            else:
                finish = text.index("          .SECTION    B,DATA,ALIGN=8", at.end())
                parts = ("SURFC", "SurfListEnd", text[at.end():finish])
            section, dest, block = parts
            body = re.sub(rf"\b{label}\b", dest, body)
            new.append(f"          .SECTION    {section},DATA,ALIGN=4\n{dest}:\n" + block)
        if lib == "kmsurfac":
            body = re.sub(r"\bL409\b", "SurfRenderDirect", body)
            a = text.index("_kmSetFramebufferTexture:")
            b = text.index("          .SECTION    D,DATA,ALIGN=8", a)
            tail = re.sub(r"\bL408\b", "SurfVertexBank", text[a:b])
            new.append("          .SECTION    SURFT,CODE,ALIGN=32\n" + tail)
            split1 = text.index("L486:")
            pool1 = text.index("L882:", split1)
            split2 = text.index("L623:", pool1)
            nextfn = text.index("_kmiInitRenderer:", split2)
            first = re.sub(r"(?m)^[ \t]*\.ALIGN[ \t]+32[ \t]*\n\Z", "", text[split1:pool1]).replace("L882", "SurfFlipPool")
            second = text[split2:nextfn].replace("L883", "SurfFormatPool")
            pool2 = re.search(r"(?m)^L883:[^\n]*\n", text[nextfn:])
            if pool2 is None:
                raise ValueError("Kamui format status pool is missing")
            words = text[nextfn+pool2.end():].splitlines(keepends=True)[:2]
            if len(words) != 2 or any(".DATA.L" not in row for row in words):
                raise ValueError("Kamui format status pool changed")
            new.extend(["          .SECTION    SF1,CODE,ALIGN=4\n" + first,
                        "          .SECTION    SF2,CODE,ALIGN=4\n" + second,
                        "          .SECTION    SFPOOL,DATA,ALIGN=4\nSurfFormatPool:\n" + "".join(words)])
        if lib == "kmsurfac" and entry.get("ordinary_render_prefix", False):
            if entry.get("render_init", False):
                a=text.index("\n_kmiInitRenderer:")+1
                b=text.index("\n          .ALIGN      32",a)+1
                init=text[a:b]
                if not re.search(r"(?m)^          RTS[ \t]*$\n^          NOP[ \t]*$",init):
                    raise ValueError("Kamui render initializer changed")
                if not new[-2].startswith("          .SECTION    SF2,"):
                    raise ValueError("Kamui format helper ordering changed")
                new[-2]+=init+"          .DATA.W     H'0900\n"
                new.append("          .SECTION    SRPAD,CODE,ALIGN=4\n          .DATA.W     "+
                           ",".join(["H'0900"]*12)+"\n")
            asm=compile_c(copy,Path("tools/shc-v5.0r31"),
                          flags=("-speed","-noloop","-macsave=0","-double=float","-extra=a=1800"),
                          includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
            new.append(kamui_render_ordinary_sections(text,asm.read_text(encoding="latin-1")))
        elif lib == "kmsurfac" and entry.get("direct_render", False):
            new.extend(kamui_render_direct_sections(text))
        if lib == "kmvtxbuf":
            start = text.index("_kmiAllocSysConfig:")
            stop = text.index("          .SECTION    D,DATA,ALIGN=8", start)
            data_start = text.index("L410:", stop)
            data_end = text.index("          .SECTION    C,DATA,ALIGN=8", data_start)
            names = {"L410": "VertexConfigFlags", "L411": "VertexDirectMode"}
            def config_labels(source_text):
                return re.sub(r"\b(?:L410|L411)\b", lambda m: names[m[0]], source_text)
            new.append("          .SECTION    Q,CODE,ALIGN=32\n" + config_labels(text[start:stop]))
            new.append("          .SECTION    VERTD,DATA,ALIGN=4\n" +
                       config_labels(text[data_start:data_end]))
            a = text.index("_kmCreateTABuffer:")
            b = text.index("_kmDiscardVertexBuffer:", a)
            part = config_labels(text[a:b])
            names = {"L408": "_KamuiTABuffers", "L1009": "VertexTAPool"}
            part = re.sub(r"\b(?:L408|L1009)\b", lambda m: names[m[0]], part)
            pool = re.search(r"(?m)^L1009:[^\n]*\n", text[b:])
            if pool is None:
                raise ValueError("Kamui TA constant pool is missing")
            words = text[b+pool.end():].splitlines(keepends=True)[:3]
            if len(words) != 3 or any(".DATA." not in v for v in words):
                raise ValueError("Kamui TA constant pool changed")
            new.extend(["          .SECTION    VTAC,CODE,ALIGN=32\n" + part,
                        "          .SECTION    VTAP,DATA,ALIGN=4\nVertexTAPool:\n" + "".join(words)])
        decl = "".join(f"          .EXPORT {n}\n" for n in entry["exports"])
        decl += "".join(f"          .IMPORT {n}\n" for n in entry["imports"])
        out = root / "kamui_controls.src"
        out.write_bytes((decl + "          .SECTION    P,CODE,ALIGN=32\n" + body
                         + "".join(new) + "          .END\n").encode("latin-1"))
        game = assemble_model_render(out)
    elif recipe == "shinobi-r03-fiber":
        if source != "sdk/shinobi/sg_syfb.c":
            raise ValueError(f"{source}: expected Shinobi fiber source")
        text = Path(source).read_bytes()
        old = b'char *sygFbrBuild = "\\nsyFbr Ver 1.00 Build:Sep 29 1998 15:10:08\\n";'
        us = b'char *const sygFbrBuild = "\\nsyFbr Ver 1.11 Build:Mar 01 1999 12:00:19\\n";'
        if text.count(old) != 1:
            raise ValueError(f"{source}: existing fiber build declaration changed")
        copy = root / 'us_fiber.c'
        copy.write_bytes(text.replace(old, us))
        game = compile_c(copy, Path('tools/shc-v5.1r03'), asm=False,
                         flags=('-size', '-extra=a=0'))
    elif recipe == "shinobi-r03-timer":
        if source != "sdk/shinobi/sh4tmr.c":
            raise ValueError(f"{source}: expected Shinobi timer")
        copy = root / Path(source).name
        copy.write_bytes(Path(source).read_bytes())
        asm = compile_c(copy, Path("tools/shc-v5.1r03"),
                        flags=("-size", "-macsave=0", "-double=float", "-extra=a=0"),
                        includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        text = asm.read_text(encoding="latin-1")
        pattern = r"(?m)^[ \t]*\.SECTION[ \t]+(\w+)[^\n]*\n"
        parts = list(re.finditer(pattern, text))
        end = text.index("          .END", parts[-1].end())
        units = {m[1]:text[m.start():parts[i+1].start() if i+1 < len(parts) else end]
                 for i,m in enumerate(parts)}
        decl = "".join(f"          .EXPORT {n}\n" for n in entry["exports"])
        decl += "".join(f"          .IMPORT {n}\n" for n in entry["imports"])
        out = root / "timer_core.src"
        out.write_bytes((decl + units["P"] + units["B"] + "          .END\n").encode("latin-1"))
        game = assemble_model_render(out)
    elif recipe == "sofdec-r03-native":
        src = Path(source)
        if src.parent != Path("sdk/sofdec") or not re.fullmatch(r"(?:adx|mw|sj)_[a-z0-9_]+\.c", src.name):
            raise ValueError(f"{source}: expected Sofdec source")
        copy = root / src.name
        copy.write_bytes(src.read_bytes())
        game = compile_c(copy, Path("tools/shc-v5.1r03"), asm=False,
                         flags=("-size", "-macsave=0", "-double=float", "-extra=a=0"),
                         includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
    elif recipe == "shinobi-r03-driver-slices":
        src = Path(source)
        slices = {
            "syChain.c": (None, "_syChainMasterHandlerPVR_H:", {"_syChainMasterHandlerPVR_H", "_syChainClx1Handler"}),
            "syMalloc.c": ("_syFree:", None, {"_malloc"}),
            "sySq.c": (None, None, set()),
            "syIntCtrl.c": (None, "_syIntInit:", set()),
        }
        if src.parent != Path("sdk/shinobi") or src.name not in slices:
            raise ValueError(f"{source}: expected a verified Shinobi driver slice")
        copy = root / src.name
        copy.write_bytes(src.read_bytes())
        asm = compile_c(copy, Path("tools/shc-v5.1r03"),
                        flags=("-size", "-macsave=0", "-double=float", "-extra=a=0"),
                        includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        text = asm.read_bytes().decode("latin-1")
        sections = list(re.finditer(r"(?m)^[ \t]*\.SECTION[ \t]+(\w+),[^\n]*\n", text))
        end = text.rindex(".END")
        parts = {m[1]:text[m.start():sections[i+1].start() if i+1<len(sections) else end]
                 for i,m in enumerate(sections)}
        if src.name == "syChain.c" and entry.get("part") == 2:
            code = parts["P"]
            head, tail = "_syChainMasterHandlerPVR_H:", "_syChainDeleteHandler:"
            if code.count(head) != 1 or code.count(tail) != 1:
                raise ValueError("interrupt handler boundaries changed")
            begin, end = code.index(head), code.index(tail)
            if begin >= end:
                raise ValueError("interrupt handler order changed")
            code = ("          .SECTION    IRQH,CODE,ALIGN=4\n" + code[begin:end] +
                    "          .SECTION    IRQDEL,CODE,ALIGN=4\n" + code[end:])
            tokens = set(re.findall(r"[?A-Za-z_]\w*", re.sub(r";[^\n]*", "", code)))
            labels = r"(?m)^([?A-Za-z_]\w*):"
            outside = tokens & (set(re.findall(labels, text)) - set(re.findall(labels, code)))
            if outside != {"_isrPool", "_keyTbl", "_syChainMasterHandler"}:
                raise ValueError("interrupt handler dependencies changed")
            declarations = {m[2]:m[1] for m in re.finditer(
                r"(?m)^[ \t]*\.(EXPORT|IMPORT)[ \t]+(\w+)[^\n]*\n", text) if m[2] in tokens}
            for name in sorted(outside):
                declarations[name] = "IMPORT"
            header = "".join(f"          .{op} {name}\n" for name, op in declarations.items())
            out = root / "interrupt_tail.src"
            out.write_bytes((header + code + "          .END\n").encode("latin-1"))
            game = assemble_model_render(out)
        else:
            first, last, outside = slices[src.name]
            code = parts["P"]
            if first:
                if code.count(first) != 1:
                    raise ValueError(f"{source}: driver start moved")
                code = code.splitlines()[0] + "\n" + first + code.split(first, 1)[1]
            if last:
                if code.count(last) != 1:
                    raise ValueError(f"{source}: driver end moved")
                code = code.split(last, 1)[0]
            code += parts.get("B", "")
            tokens = set(re.findall(r"[?A-Za-z_]\w*", re.sub(r";[^\n]*", "", code)))
            labels = r"(?m)^([?A-Za-z_]\w*):"
            omitted = set(re.findall(labels, "".join(parts.values()))) - set(re.findall(labels, code))
            if tokens & omitted != outside:
                raise ValueError(f"{source}: driver slice dependencies changed")
            declarations = {m[2]:m[1] for m in re.finditer(
                r"(?m)^[ \t]*\.(EXPORT|IMPORT)[ \t]+(\w+)[^\n]*\n", text) if m[2] in tokens}
            for name in sorted(outside):
                declarations[name] = "IMPORT"
            header = "".join(f"          .{op} {name}\n" for name, op in declarations.items())
            out = root / "driver_slice.src"
            out.write_bytes((header + code + "\n          .END\n").encode("latin-1"))
            game = assemble_model_render(out)
    elif recipe == "shinobi-r03-gdctl-tail":
        if source != "sdk/shinobi/gdctl.c":
            raise ValueError(f"{source}: expected GD controller source")
        copy = root / "gdctl.c"
        copy.write_bytes(Path(source).read_bytes())
        asm = compile_c(copy, Path("tools/shc-v5.1r03"),
                        flags=("-size", "-macsave=0", "-double=float", "-extra=a=0"),
                        includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        text = asm.read_bytes().decode("latin-1")
        tail = re.search(r"(?ms)^L631:[ \t]*; function: gdc_get_drv_stat.*?(?=^[ \t]*\.SECTION[ \t]+C,)", text)
        if tail is None or "_gdFsGetGdDcf:" not in tail[0]:
            raise ValueError("GD controller suffix boundary changed")
        tokens = set(re.findall(r"\b\w+\b", re.sub(r";[^\n]*", "", tail[0])))
        labels = r"(?m)^(\w+):"
        if tokens & (set(re.findall(labels, text)) - set(re.findall(labels, tail[0]))) != {"L685"}:
            raise ValueError("GD controller suffix dependencies changed")
        # The suffix refers to the native controller callback table. Its
        # prefix functions are a different release phase; don't emit that table.
        code = re.sub(r"\bL685\b", "_us_gd_dcf_table", tail[0])
        decl = re.finditer(r"(?m)^[ \t]*\.(IMPORT|EXPORT)[ \t]+(\w+)[^\n]*\n", text)
        header = "".join(m[0] for m in decl if m[2] in tokens)
        out = root / "gdctl_tail.src"
        out.write_bytes((header + "          .IMPORT _us_gd_dcf_table\n"
                         + "          .SECTION    P,CODE,ALIGN=4\n" + code + "          .END\n").encode("latin-1"))
        game = assemble_model_render(out)
    elif recipe == "shinobi-r03-settings-code":
        src = Path(source)
        if src.parent != Path("sdk/shinobi") or src.name not in {"sg_sybt.c", "sg_syrtc.c", "lcdvms.c", "sg_sycf.c", "sybtcfg.c"}:
            raise ValueError(f"{source}: expected a Shinobi settings source")
        copy = root / src.name
        copy.write_bytes(src.read_bytes())
        asm = compile_c(copy, Path("tools/shc-v5.1r03"),
                        flags=("-size", "-macsave=0", "-double=float", "-extra=a=0"),
                        includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        text = asm.read_bytes().decode("latin-1")
        sections = list(re.finditer(r"(?m)^[ \t]*\.SECTION[ \t]+(\w+),[^\n]*\n", text))
        end = text.rindex(".END")
        body = {m[1]: text[m.start():sections[i+1].start() if i+1<len(sections) else end]
                for i,m in enumerate(sections)}
        # The JP build strings are not used by these verified routines.
        # Keep the RTC calendar tables and work storage, not the build tag.
        code = body["P"]
        if src.name == "lcdvms.c":
            code += body["B"]
        if src.name == "sg_sycf.c":
            stop = re.search(r"(?m)^_sygCfgBuild:", body["D"])
            if stop is None or "_sygCfgBufAddr:" not in body["D"][:stop.start()]:
                raise ValueError("console setting storage moved")
            code += body["D"][:stop.start()]

        if src.name == "sg_syrtc.c":
            tag = re.search(r"(?m)^\w+:[^\n]*\n[ \t]*\.DATA\.B[ \t]+H'0A[^\n]*\n"
                            r"[ \t]*\.SDATA[ \t]+\"syRtc Ver ", body["C"])
            if tag is None:
                raise ValueError("RTC build identifier moved")
            code += body["C"][:tag.start()] + body["B"]
        symbols = set(re.findall(r"\b\w+\b", re.sub(r";[^\n]*", "", code)))
        declarations = re.finditer(r"(?m)^[ \t]*\.(EXPORT|IMPORT)[ \t]+(\w+)[^\n]*\n", text)
        header = "".join(m[0] for m in declarations if m[2] in symbols)
        out = root / "settings_code.src"
        out.write_bytes((header + code + "\n          .END\n").encode("latin-1"))
        game = assemble_model_render(out)
    elif recipe == "shinobi-r03-vmsapi-us-bss":
        if source != "sdk/shinobi/vmsapi.c":
            raise ValueError(f"{source}: expected VMS backup interface")
        # The US frame-function server does not allocate the old DMA chain ID.
        # Leaving that unused JP slot would overlap the native VMU LCD buffer.
        body = Path(source).read_bytes()
        key = b"SYCHAIN buChID;"
        if body.count(key) != 1:
            raise ValueError("expected the legacy VMS DMA chain identifier")
        copy = root / "vmsapi.c"
        copy.write_bytes(body.replace(key, b"#ifndef SA_US\nSYCHAIN buChID;\n#endif"))
        game = compile_c(copy, Path("tools/shc-v5.1r03"), asm=False,
                         flags=("-double=float", "-size", "-macsave=0", "-extra=a=0"),
                         includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
    elif recipe == "shinobi-r03-native-0":
        src = Path(source)
        if src.parent != Path("sdk/shinobi") or not re.fullmatch(r"[a-zA-Z0-9_]+\.c", src.name):
            raise ValueError(f"{source}: expected Shinobi C source")
        copy = root / src.name
        copy.write_bytes(src.read_bytes())
        game = compile_c(copy, Path("tools/shc-v5.1r03"), asm=False,
                         flags=("-double=float", "-size", "-macsave=0", "-extra=a=0"),
                         includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
    elif recipe == "shinobi-r03-pstm":
        src = Path(source)
        if src.parent != Path("sdk/shinobi") or not re.fullmatch(r"sd_(?:pstm|midi|snd|qsnd|memblk|drv|2nd_host_cmd|prim_host_cmd|set_host|sys_flush_host)_[a-z0-9_]+\.c", src.name):
            raise ValueError(f"{source}: expected Shinobi audio source")
        copy = root / src.name
        copy.write_bytes(src.read_bytes())
        game = compile_c(copy, Path("tools/shc-v5.1r03"), asm=False,
                         flags=("-size", "-macsave=0", "-double=float", "-extra=a=0"),
                         includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
    elif recipe == "shinobi-r03-gdfs-main":
        if source != "sdk/shinobi/gdfs.c":
            raise ValueError(f"{source}: expected GDFS main")
        header = Path("sdk/shinobi/gdfs.h").read_text()
        pattern = r"(?m)^(    volatile Bool f_svr;[^\n]*\n)(    volatile GDFS now_work;[^\n]*\n)"
        header, count = re.subn(pattern, r"\2\1", header)
        code = Path(source).read_bytes()
        if count != 1 or code.count(b'"shinobi/gdfs.h"') != 1:
            raise ValueError("GD file work layout changed")
        copy = root / Path(source).name
        copy.write_bytes(code.replace(b'"shinobi/gdfs.h"', b'"gdfs_for_us.h"'))
        (root / "gdfs_for_us.h").write_text(header, newline="\n")
        asm = compile_c(copy, Path("tools/shc-v5.1r03"),
                        flags=("-size", "-macsave=0", "-double=float", "-extra=a=0"),
                        includes=f"{root.as_posix()},sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        text = asm.read_text(encoding="latin-1")
        def between(left, right):
            start = text.index("\n" + left + ":") + 1
            end = text.index("\n" + right + ":", start) + 1
            return text[start:end]

        def symbolic_label(kind, name):
            pat = rf"(?m)^(\w+):[^\n]*; {kind}: {name}\s*$"
            labels = re.findall(pat, text)
            if len(labels) != 1:
                raise ValueError(f"unexpected GD compiler label for {name}")
            return labels[0]

        iso = symbolic_label("static", "iso_vd_id")
        dma = symbolic_label("function", "gdfs_cddmae_handler")
        head = between("_gdFsGetLE4", "_gdFsGetStatG")
        read = between("_gdFsReadWG", dma)
        info = between("_gdFsDaGetInfoG", "_gdFsIsTrayOpenG")
        iso_body = re.search(rf"(?m)^{iso}:[^\n]*\n((?:[ \t]+\.[^\n]*\n)+)", text)
        if not iso_body:
            raise ValueError("GD compiler no longer emits the ISO descriptor")

        def pool_label(body, dest, target):
            pat = rf"(?m)^[ \t]+MOV\.L\s+(L\d+)(?:\+\d+)?,{dest}\s*;\s*{target}\s*$"
            labels = re.findall(pat, body)
            if len(labels) != 1:
                raise ValueError(f"unexpected GD compiler pool for {target}")
            return labels[0]

        head_pool = pool_label(head, "R7", iso)
        read_pool = pool_label(read, "R3", "_gd_wk")
        info_pool = pool_label(info, "R12", "_gd_wk")

        def pool_data(name, words):
            """Extract leading literal directives and their original offsets."""
            at = text.index("\n" + name + ":") + 1
            inside = text[at:].splitlines()[1:]
            out, offset = [], 0
            for line in inside:
                m = re.fullmatch(r"[ \t]+\.(RES|DATA)\.([WL])[ \t]+(\S+)[ \t]*", line)
                if m is None:
                    break
                op, kind, value = m.groups()
                width = {"W": 2, "L": 4}[kind]
                if op == "DATA":
                    out.append((offset, line + "\n", value))
                    if len(out) == words:
                        return out
                    offset += width
                else:
                    offset += width * int(value)
            raise ValueError(f"incomplete GD compiler literal pool {name}")

        def reassign(body, original, replacement, values, offsets, leading):
            rows = pool_data(original, len(values))
            if [value for _, _, value in rows] != values:
                raise ValueError(f"unexpected GD compiler literals in {original}")
            mapped = dict(zip((pos for pos, _, _ in rows), offsets))

            def rewrite(match):
                old = int(match[1] or 0)
                if old not in mapped:
                    raise ValueError(f"unplaced GD literal offset in {original}+{old}")
                return replacement + (f"+{mapped[old]}" if mapped[old] else "")

            # The pool's absolute addresses are fixed by the ROM link layout;
            # old and new SHC output may align the pool header differently.
            body = re.sub(rf"\b{original}(?:\+(\d+))?\b", rewrite, body)
            emitted = ["          .RES.W " + str(leading) + "\n"] if leading else []
            emitted.append(replacement + ":\n")
            end = 0
            for (_, directive, value), offset in zip(rows, offsets):
                pad = offset - end
                if pad:
                    assert pad == 2
                    emitted.append("          .RES.W 1\n")
                if value == iso:
                    directive = directive.replace(iso, "GdfsIsoDescriptor")
                emitted.append(directive)
                end = offset + (4 if ".DATA.L" in directive else 2)
            return body, "".join(emitted)

        head, hp = reassign(head, head_pool, "GdfsHeadPool", [iso, "_gd_wk", "_gdDecSubcode"], [0, 4, 8], 2)
        read, rp = reassign(read, read_pool, "GdfsReadPool", ["H'0104", "_gd_wk", "_gdFsReopenHn", "_gdFsRead", "_gdGdcG1DmaEnd"], [0, 2, 6, 10, 14], 1)
        info, ip = reassign(info, info_pool, "GdfsInfoPool", ["H'FF0F", "_gd_wk", "_gdFsReopenHn"], [0, 4, 8], 0)

        def section(name, kind, content):
            return f"          .SECTION    {name},{kind},ALIGN=4\n" + content

        out = root / "gdfs_selected.src"
        parts = [
            section("GHEAD", "CODE", head),
            section("GSYNC", "CODE", read),
            section("GINFO", "CODE", "          .RES.W 1\n" + info),
            section("GHPOOL", "DATA", hp),
            section("GSPOOL", "DATA", rp),
            section("GIPOOL", "DATA", ip),
            section("GISO", "DATA", "GdfsIsoDescriptor:\n" + iso_body[1]),
        ]
        export = "".join(f"          .EXPORT {n}\n" for n in entry["exports"])
        imports = "".join(f"          .IMPORT {n}\n" for n in entry["imports"])
        out.write_bytes((export + imports + "".join(parts) + "          .END\n").encode("latin-1"))
        game = assemble_model_render(out)
    elif recipe == "shinobi-r03-gdfs-handle-reader":
        if source != "sdk/shinobi/gdfshn.c":
            raise ValueError(f"{source}: expected GD file handles")
        # US reads and writes now_work at offset 28, not the JP offset 32.
        # This unit does not reference f_svr. Keep other members in place.
        header = Path("sdk/shinobi/gdfs.h").read_text()
        pat = r"(?m)^(    volatile Bool f_svr;[^\n]*\n)(    volatile GDFS now_work;[^\n]*\n)"
        header, count = re.subn(pat, r"\2\1", header)
        code = Path(source).read_bytes()
        if count != 1 or b"f_svr" in code or code.count(b'"shinobi/gdfs.h"') != 1:
            raise ValueError("GD file work layout changed")
        copy = root / Path(source).name
        copy.write_bytes(code.replace(b'"shinobi/gdfs.h"', b'"gd_work_us.h"'))
        (root / "gd_work_us.h").write_text(header, newline="\n")
        asm = compile_c(copy, Path("tools/shc-v5.1r03"),
                        flags=("-size", "-macsave=0", "-double=float", "-extra=a=0"),
                        includes=f"{root.as_posix()},sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        text = asm.read_text(encoding="latin-1")
        start = text.index("_gdFsClose:")
        end = text.index("_gdFsStopRd:", start)
        body = text[start:end]
        pool = re.findall(r"(?m)^L1031:[^\n]*\n([ \t]*\.DATA\.W[^\n]*)$", text[end:])
        if len(pool) != 1 or body.count("L1031") != 2:
            raise ValueError("GD file read-mask literal changed")
        body = body.replace("L1031", "SeekStatusMask")
        decl = "".join(f"          .EXPORT {n}\n" for n in entry["exports"])
        decl += "".join(f"          .IMPORT {n}\n" for n in entry["imports"])
        a = text.index("_gdFsGetErrStat:", end)
        status = text[a:text.index("          .END", a)]
        # gdFs 1.07 already puts the stop-read pool before callback registration.
        if not status.index("L1032:") < status.index("_gdFsEntryRdEndFunc:") or status.count("L1033,R2") != 3:
            raise ValueError("GD file callback pool changed")
        out = root / "gd_handle_reader.src"
        out.write_bytes((decl + "          .SECTION    P,CODE,ALIGN=4\n" + body
                         + "          .SECTION    GDMASK,DATA,ALIGN=4\nSeekStatusMask:\n"
                         + pool[0] + "\n          .SECTION    GDTAIL,CODE,ALIGN=4\n"
                         + status + "          .END\n").encode("latin-1"))
        game = assemble_model_render(out)
    elif recipe == "shinobi-r03-mpapi-phases":
        if source != "sdk/shinobi/mpapi.c":
            raise ValueError(f"{source}: expected Shinobi Maple API")
        os.environ.update(US_SCRATCH=root.as_posix(), US_SHC="5.1r03", US_EXTRA="1800")
        cmd = matcher.load_commands("1st_read")[source]
        if cmd.count("-code=machinecode") != 1:
            raise ValueError("Maple API compiler mode changed")
        obj, log = matcher.compile_us(source, cmd.replace("-code=machinecode", "-code=asmcode"))
        if not obj:
            raise ValueError(log)
        text = obj.with_suffix(".src").read_bytes().decode("latin-1")
        label = "_mpdrv_frame_recv_pre:"
        if text.count(label) != 1:
            raise ValueError("Maple receive phase entry changed")
        # US's preceding send routine is twelve bytes longer. Preserve its
        # reserved gap while the assembler rebinds the shared literal pools.
        out = root / "maple_api_phases.src"
        if not entry.get("maple_send_native", False):
            text = text.replace(label, "          .RES.W      6\n" + label)
        out.write_bytes(text.encode("latin-1"))
        game = assemble_model_render(out)
    elif recipe == "shinobi-r03-maple-info":
        if source != "sdk/shinobi/kdapi.c":
            raise ValueError(f"{source}: expected Shinobi Maple API")
        copy = root / Path(source).name
        copy.write_bytes(Path(source).read_bytes())
        asm = compile_c(copy, Path("tools/shc-v5.1r03"),
                        flags=("-size", "-macsave=0", "-double=float", "-extra=a=1800"),
                        includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        text = asm.read_text(encoding="latin-1")
        fd = text.index("_kdDevGetFD:")
        storage = text.index("_kdDevGetStorageInfo:", fd)
        sip = text.index("_kdDevGetSIPInfo:", storage)
        vib = text.index("_kdDevGetVibrationInfo:", sip)
        # The compiler renumbers local labels when unrelated functions change.
        # Follow the constant load in kdDevGetFD to the emitted mask instead.
        match = re.search(r"(?m)^[ \t]*MOV\.L[ \t]+(L\d+)\+24,[^\n;]+;[ \t]*H'80000000",
                          text[fd:storage])
        if match is None:
            raise ValueError("Maple function data mask load changed")
        label = match[1]
        pool = text.index("\n" + label + ":", fd, storage) + 1
        words = re.findall(r"(?m)^([ \t]*\.DATA\.L[ \t]+[^\n]+)$", text[pool:storage])
        if len(words) != 7 or words[6].split()[-1] != "H'80000000":
            raise ValueError("Maple function data mask layout changed")
        export = "".join(f"          .EXPORT {n}\n" for n in entry["exports"])
        prologue = re.sub(r"(?m)^[ \t]*\.ALIGN[ \t]+(?:4|32)[ \t]*\n\Z", "", text[fd:pool])
        prefix = prologue.replace(label + "+24", "MapleFunctionMask") + text[storage:sip]
        mask = words[6]
        pack = (export + "          .SECTION    PA,CODE,ALIGN=4\n          .RES.W 1\n" + prefix
                + "          .SECTION    FD,DATA,ALIGN=4\nMapleFunctionMask:\n" + mask + "\n"
                + "          .SECTION    PB,CODE,ALIGN=4\n" + text[sip:vib]
                + "          .END\n")
        out = root / "maple_info.src"
        out.write_bytes(pack.encode("latin-1"))
        game = assemble_model_render(out)
    elif recipe == "ninja-r03-pvm-reader-prefix":
        if source != "sdk/ninja/njLoadTexturePvmFile.c":
            raise ValueError(f"{source}: expected Ninja PVM reader")
        copy = root / Path(source).name
        copy.write_bytes(Path(source).read_bytes())
        asm = compile_c(copy, Path("tools/shc-v5.1r03"),
                        flags=("-size", "-macsave=0", "-double=float", "-extra=a=0"),
                        includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        text = asm.read_text(encoding="latin-1")
        start = text.index("_njMemOpen:")
        end = text.index("_njLoadTexturePvmFile:", start)
        tail = text.index("          .SECTION    C,DATA,ALIGN=4", end)
        body = text[start:end]
        # SHC order of the consecutive accepted chunk tags differs in US.
        # Permute only the seven emitted constants; the comparison chain
        # already reads these slots in order and branches to one handler.
        pool = (r"(?m)(?:^[ \t]*\.DATA\.L[ \t]+H'[0-9A-F]{8}[ \t]*\n){7}")
        def reorder(match):
            lines = match[0].splitlines(keepends=True)
            return "".join(lines[i] for i in (3, 4, 1, 0, 2, 5, 6))
        body, count = re.subn(pool, reorder, body)
        if count != 1:
            raise ValueError("Ninja PVM reader chunk tag pool changed")
        # In the US archive loader the larger file path pushes the end of
        # the memory path outside BSR range. Keep the four near calls in
        # the entry reader and use the compiler's shared far-call pool
        # for the later reads and seeks.
        entries = text.index("_njSetTexListToPvmM:", end)
        search = text.index("_njSearchPvrChunkM:", entries)
        limit = text.index("_njLoadTexturePvmMemory:", search)
        names = ("_njSetTexListToPvmM", "_njSearchPvrChunkM", "_njSetInfo")
        if not all(name + ":" in text[entries:limit] for name in names):
            raise ValueError("Ninja memory reader changed")
        listing, chunk = text[entries:search], text[search:limit]
        pool_name = re.search(r"(?m)^(L\d+):[^\n]*\n\s+\.DATA.W\s+H'0158", listing)[1]
        listing, constants = listing.split(pool_name + ":")
        values = constants.strip().splitlines()
        if [v.split()[-1] for v in values[7:]] != ["H'FFFF0000", "_njMemCopy", "H'01000000"]:
            raise ValueError("Ninja memory entry constants changed")
        for before, after in ((24, 4), (28, 8), (32, 12), (2, 0)):
            listing = listing.replace(pool_name + "+" + str(before) + ",", pool_name + "+" + str(after) + ",")
        listing += pool_name + ":\n" + "\n".join([values[1], "          .RES.W     1"] + values[7:]) + "\n"
        listing = listing.replace(pool_name + "+0,", pool_name + ",")
        literals = re.search(r"(?m)^(L\d+):[^\n]*\n\s+\.DATA.W\s+H'EFEC", chunk)[1]
        late = re.search(r"(?m)^(L\d+):[^\n]*\n\s+\.DATA.W\s+H'1014", text[limit:tail])[1]
        late_words = text[text.index(late + ":", limit):tail].splitlines()[:7]
        if [v.split()[-1] for v in late_words[1:6]] != ["H'1014", "1", "_njMemRead", "_njMemFseek", "H'54525650"]:
            raise ValueError("Ninja memory reader trailing pool changed")
        first, rest = chunk.split(literals + ":")
        words = rest.splitlines()
        words.insert(7, "          .RES.W      1")
        tags, calls = words[8:15], words[15:20]
        if [v.split()[-1] for v in calls] != ["_njSetPaletteBank", "_njMemRead", "_njMemFseek", "_njSetPaletteMode", "_njSetPaletteData"]:
            raise ValueError("Ninja memory reader call pool changed")
        offsets = {12: 18, 16: 22, 20: 26, 24: 30, 28: 34, 32: 38, 36: 42,
                   40: 46, 44: 14, 48: 50, 52: 54, 56: 58}
        first = re.sub(literals + r"\+(\d+),",
                       lambda m: literals + "+" + str(offsets.get(int(m[1]), int(m[1]))) + ",", first)
        # Loads can move up past argument setup, but not across calls.
        lines = first.splitlines()
        calls_far = [(i, line.split()[-1]) for i, line in enumerate(lines) if line.strip().startswith("BSR")]
        if [name for _, name in calls_far] != ["_njMemRead"] * 3:
            raise ValueError("Ninja memory reader call schedule changed")
        for (i, name), (reg, advance) in reversed(list(zip(calls_far, [(3, 2), (3, 1), (2, 2)]))):
            if i == calls_far[2][0]:
                lines[i-2], lines[i-1] = lines[i-1], lines[i-2]
            lines[i] = f"          JSR         @R{reg}"
            slot = 14 if name == "_njMemRead" else 50
            lines.insert(i-advance, f"          MOV.L       {literals}+{slot},R{reg}")
        lines += [literals + ":"] + words[1:8] + [calls[1]]
        lines += [tags[i] for i in (3, 4, 1, 0, 2, 5, 6)]
        lines += [calls[i] for i in (0, 2, 3, 4)] + words[20:]
        body += "          .SECTION    PMEM,CODE,ALIGN=4\n" + listing + "\n".join(lines) + "\n"
        body += "          .SECTION    KMEM,DATA,ALIGN=4\n" + "\n".join(late_words) + "\n"
        # The file reader's first two literal pools cover opening the file,
        # reading PVMH and selecting the destination texture. Keep compiler
        # branches into the unresolved case bodies at their US PCs.
        file_text = text[end:entries]
        file_end = re.search(r"(?m)^L\d+:\s*; case label", file_text).start()
        file_body = file_text[:file_end]
        defined = set(re.findall(r"(?m)^(L\d+):", file_body))
        outgoing = re.findall(r"(?m)^\s+(?:BT|BRA)\s+(L\d+)\s*$", file_body)
        targets = list(dict.fromkeys(x for x in outgoing if x not in defined))
        if len(targets) != 6:
            raise ValueError("Ninja PVM reader dispatch changed")
        failure, check, other_bank, listed, unlisted, step = targets
        for symbol, address in ((failure, 0x8c607e2a), (check, 0x8c607e7a),
                                (other_bank, 0x8c6074b0), (listed, 0x8c6078dc),
                                (unlisted, 0x8c607be6), (step, 0x8c607e76)):
            file_body += f"{symbol} .EQU _njLoadTexturePvmFile+{address - 0x8c60729c}\n"
        body += "          .SECTION    PFILE,CODE,ALIGN=4\n" + file_body
        body += text[tail:]
        defs = set(re.findall(r"(?m)^(\w+):", body))
        words = set(re.findall(r"\b\w+\b", re.sub(r";[^\n]*", "", body)))
        decl = "".join(f"          .{op:<10} {name}\n"
                       for op, name in re.findall(
                           r"(?m)^[ \t]*\.(EXPORT|IMPORT)[ \t]+(\w+)", text[:start])
                       if (op == "EXPORT" and name in defs and name in entry.get("exports", {}))
                       or (op == "IMPORT" and name in words))
        out = root / "pvm_reader.src"
        out.write_bytes((decl + "          .SECTION    P,CODE,ALIGN=4\n" + body).encode("latin-1"))
        game = assemble_model_render(out)
    elif recipe == "sofdec-r03-audio-messages":
        if source != "sdk/sofdec/mw_rna.c":
            raise ValueError(f"{source}: expected Sofdec audio renderer")
        copy = root / Path(source).name
        copy.write_bytes(Path(source).read_bytes())
        asm = compile_c(copy, Path("tools/shc-v5.1r03"),
                        flags=("-size", "-macsave=0", "-double=float", "-extra=a=0"),
                        includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
        data = root / "audio_renderer.src"
        data.write_bytes(audio_118(asm.read_text(encoding="latin-1")).encode("latin-1"))
        game = assemble_model_render(data)
    elif recipe in {"runtime-us-setjmp", "shinobi-us-low-kcfg"}:
        expected = ("sdk/runtime/setjmp.src" if recipe == "runtime-us-setjmp"
                    else "sdk/shinobi/kcfg.src")
        if source != expected:
            raise ValueError(f"{source}: unexpected US assembler variant")
        text = Path(source).read_text(encoding="latin-1")
        if recipe == "runtime-us-setjmp":
            # US stores FR3 and FR5 in their natural order; the JP
            # runtime source already records why the two are swapped there.
            first, second = "FR3,@-R4", "FR5,@-R4"
            if text.count(first) != 1 or text.count(second) != 1:
                raise ValueError("setjmp's register stores changed")
            text = text.replace(first, "{slot}").replace(second, first).replace("{slot}", second)
        else:
            # A second keyboard configuration stub has the same SDK name.
            # Keep the existing symbol bound, and give this copy its own name.
            text, count = re.subn(r"\b_kbCfgIni\b", "_us_kbCfgIni_low", text)
            if count != 2:
                raise ValueError("keyboard API declaration changed")
        copy = root / Path(source).name
        copy.write_bytes(text.encode("latin-1"))
        game = assemble(copy, "-sjis", "-private")
    elif recipe in {"shinobi-src", "runtime-src", "game-src", "ninja-src"}:
        asm_source = Path(source)
        directory = Path({"shinobi-src": "sdk/shinobi", "runtime-src": "sdk/runtime", "game-src": "src", "ninja-src": "sdk/ninja"}[recipe])
        # The JP Makefile discovers every .src in sdk/. Keep US-exclusive
        # native Ninja source under the version instead of that discovery root.
        us_only = (recipe in {"ninja-src", "shinobi-src"} and asm_source.parent == Path("versions/us") / recipe.removesuffix("-src"))
        if (not (asm_source.is_relative_to(directory) or us_only)
                or ".." in asm_source.parts or asm_source.suffix != ".src"):
            raise ValueError(f"{source}: expected assembler source under {directory}")
        copy = root / asm_source.name
        source_bytes = asm_source.read_bytes()
        if entry.get("us_billboard_aspect", False):
            if recipe != "ninja-src" or asm_source != Path("sdk/ninja/njSprite.src"):
                raise ValueError(f"{source}: US billboard aspect requires the Ninja sprite source")
            source_bytes = sprite_us_billboard_aspect(source_bytes)
        copy.write_bytes(source_bytes)
        # SHC emits PC-relative accesses to literal pools placed separately.
        # Existing helper permits only assembly-time deferrals; link and digest still check them.
        if source in {"versions/us/ninja/kmStatusUS.src", "versions/us/ninja/kmFogUS.src", "versions/us/ninja/kmTimeoutUS.src"}:
            game = assemble_model_render(copy)
        else:
            game = assemble(copy, "-sjis", "-private")
    elif recipe == "shinobi-overlay-r26":
        if source != "sdk/shinobi/ov_main.c":
            raise ValueError(f"{source}: expected the overlay library source")
        copy = root / Path(source).name
        copy.write_bytes(Path(source).read_bytes())
        game = compile_c(copy, Path("tools/shc-v5.0r26"), asm=False,
                         flags=("-speed", "-extra=a=c00", "-section=p=PSG,c=CSG,d=DSGLH,b=BSG"))
    elif recipe == "generated-r03-data":
        generated = Path(source)
        if generated.parent != Path("build/gen/1st_read") or not re.fullmatch(r"d_[0-9a-f]{8}\.c", generated.name):
            raise ValueError(f"{source}: expected a generated primary image data source")
        text = generated.read_text()
        adjustment = spec.get("us_adjustment")
        if adjustment is not None:
            adjustments = {
                "object-table-tail": ("d_8c1b5a18.c", "Uint32 dat_8c1cffbc[1] = { 0 };", ""),
                "path-table-head": ("d_8c1d1d88.c", "Uint32 dat_8c1d1d88[2] = { 0 };",
                                    "Uint32 dat_8c1d1d88[1] = { 0 };"),
            }
            unit, before, after = adjustments[adjustment]
            if generated.name != unit or text.count(before) != 1:
                raise ValueError(f"{source}: US generated data boundary changed")
            text = text.replace(before, after)
        for symbol in spec.get("null_texture_names", ()):
            if not re.fullmatch(r"dat_[0-9a-f]{8}", symbol):
                raise ValueError(f"invalid US texture name: {symbol}")
            text, declarations = re.subn(r"(?m)^extern char " + symbol + r"\[\];\n", "", text)
            text, fields = re.subn(r"(\{[ \t]*)" + symbol + r"(?=,[ \t]*0x0,[ \t]*0x0[ \t]*\})",
                                   r"\g<1>0", text)
            if declarations != 1 or fields < 1 or re.search(r"\b" + symbol + r"\b", text):
                raise ValueError(f"{source}: US texture name use changed: {symbol}")
        copy = root / generated.name
        copy.write_bytes(text.encode())
        game = compile_c(copy, Path("tools/shc-v5.1r03"), asm=False, includes="sdk/include,src,modules")
        actual_layout = section_table(game)
        if set(actual_layout) != {"D"} or actual_layout["D"][1:] != (4, False):
            raise ValueError(f"{source}: expected a four-aligned initialized data section")
    elif recipe in {"fonts", "r03-cdata"}:
        game = compile_data(root, source, recipe == "fonts")
    elif recipe == "us-image-body":
        # a data source whose body has no other known source: its .inc is
        # written from the US image at build time, as the JP build's bodies
        # are from the disc, and never committed
        body = spec["body"]
        image = Path("orig/us/1ST_READ.BIN").read_bytes()
        start = body["address"] - 0x8c010000
        words = image[start:start + body["size"]]
        if len(words) != body["size"] or body["size"] % 4:
            raise ValueError(f"{source}: US image body out of range")
        inc = root / body["include"]
        inc.write_text("".join(f"0x{int.from_bytes(words[i:i + 4], 'little'):08x},\n"
                               for i in range(0, len(words), 4)))
        copy = root / Path(source).name
        copy.write_bytes(Path(source).read_bytes())
        game = compile_c(copy, Path("tools/shc-v5.1r03"), asm=False,
                         includes=f"sdk/include,src,{root.as_posix()}")
    inventory_exports = {}
    if recipe is not None:
        if recipe not in EXTRA_SDK_ROUTES and recipe not in {"runtime-r03-float-wrappers", "kamui-r03-opb-masks", "kamui-r03-system-metrics", "kamui-r03-driver-helpers", "kamui-r03-dma-init-tail", "ninja-r03-camera-setup", "ninja-r03-print-debug", "ninja-r03-km-pointer-prefix", "ninja-r03-km-parameter-headers", "ninja-r03-km-texture-number", "ninja-r03-km-cached-texture", "ninja-r03-km-intensity-headers", "ninja-r03-km-color-modes", "ninja-r03-km-tail-setters", "ninja-r10-lights-trim", "ninja-r10-lights-trim-native", "ninja-r03-lights-native-tail", "ninja-r32-asm", "ninja-r03-asm", "ninja-r03-sdk-model", "ninja-r03-point-loops", "ninja-r03-model-render-sections", "ninja-r03-clip-four", "ninja-r32-motion-angle-block", "ninja-r32-motion-step-zero", "ninja-r10-lights", "ninja-r10-lights-prefix", "ninja-r03-camera-matrix", "ninja-r03-native-400", "ninja-r03-native-0", "ninja-r03-line2d-native", "ninja-r04-polygon", "texture-names-r03", "fog-editor-r03-layout", "fog-editor-r03-whole", "kamui-r03", "kamui-r31", "ninja-unit-matrix", "ninja-global-declarations", "ninja-function-range", "sdk-asm-routine-range", "kamui-r31-native-bmp-helpers", "kamui-r31-framebuffer-lists", "kamui-r31-surface-flip", "kamui-r31-vtx-all", "shinobi-r03-fiber", "shinobi-r03-timer", "shinobi-r03-driver-slices", "shinobi-r03-gdctl-tail", "shinobi-r03-settings-code", "shinobi-r03-vmsapi-us-bss", "shinobi-r03-native-0", "shinobi-r03-pstm", "shinobi-r03-gdfs-main", "shinobi-r03-gdfs-handle-reader", "shinobi-r03-mpapi-phases", "shinobi-r03-maple-info", "ninja-r03-pvm-reader-prefix", "sofdec-r03-audio-messages", "sofdec-r03-native", "runtime-us-setjmp", "shinobi-us-low-kcfg", "shinobi-src", "runtime-src", "game-src", "ninja-src", "shinobi-overlay-r26", "shinobi-vmsapi-r03-server", "shinobi-vmsphys-r03-size", "shinobi-vmscmd-r03-size", "kamui-r31-interrupt-prefix", "kamui-r31-texture-prefix", "kamui-r31-texture-suffix", "generated-r03-data", "fonts", "r03-cdata", "us-image-body"}:
            raise ValueError(f"{source}: unknown compiler recipe {recipe!r}")
        actual = section_table(game)
        if {n: v[0] for n, v in actual.items()} != {n: v[1] for n, v in entry["sections"].items()}:
            raise ValueError(f"{source}: dedicated recipe section sizes changed")
        names = list(actual)
        exports = {n: entry["sections"][names[i]][0] + offset
                   for n, (i, offset) in definitions(game).items() if i is not None}
        if recipe == "generated-r03-data":
            encoded = json.dumps(exports, sort_keys=True, separators=(",", ":")).encode()
            if entry["exports"] or sha256(encoded).hexdigest() != entry["exports_sha256"]:
                raise ValueError(f"{source}: generated export inventory changed")
            inventory_exports = {"exports": exports}
        elif exports != entry["exports"]:
            raise ValueError(f"{source}: dedicated recipe export inventory changed")
        if references(game) - exports.keys() != entry["imports"].keys():
            raise ValueError(f"{source}: dedicated recipe import inventory changed: {sorted((references(game) - exports.keys()) ^ entry['imports'].keys())}")
    else:
        os.environ.update(US_SCRATCH=root.as_posix(),US_SHC="5.1r03",US_EXTRA="1800")
        if "part" in entry:
            part = entry["part"]
            count = int(matcher.per_source().get(source, {}).get("parts", 0))
            if type(part) is not int or not 1 <= part <= count:
                raise ValueError(f"{source}: invalid US part {part!r}")
            os.environ["US_DEFINE"] = f",US_PART={part}"
        game,err=matcher.compile_us(source,matcher.load_commands("1st_read")[source])
        if not game: raise ValueError(err)
    if "data" not in spec:
        if proof is not None:
            raise ValueError("code-only object has no models to discover")
        return {"game": game.as_posix(), **inventory_exports}

    base=0x8c010000
    generated=Path(spec["data"]).read_text()
    defrx=re.compile(r"(?ms)^([A-Za-z_][A-Za-z_0-9]*)(\s+)([A-Za-z_]\w*)(\[[^\n]*?\])? = \{.*?^\};")
    items={m[3]:m for m in defrx.finditer(generated)}
    roots = spec["roots"]
    todo = list(roots)
    defs={}
    while todo:
        name=todo.pop()
        if name in defs: continue
        m=items[name]
        defs[name]=m
        todo.extend(sorted(set(re.findall(r"\w+",m[0]))&items.keys()-defs.keys()))
    parsed=list(defs.items())
    deps_c="#include <ninja.h>\n"+"\n".join(f"extern {d[1]} {name}{d[4] or ''};" for name,d in parsed)+"\n"
    deps_c+="\n".join(f"#pragma section X{i}\n{d[0]}" for i,(name,d) in enumerate(parsed))+"\n"
    p = root / (unit + ".c")
    p.write_bytes(deps_c.encode())
    asset=compile_c(p,Path("tools/shc-v5.1r03"),asm=False)
    sections=section_table(asset)
    defs_num=definitions(asset)
    for name,(s,o) in defs_num.items():
        assert o==0 and s is not None
    sec_for={name[1:]:list(sections)[s] for name,(s,o) in defs_num.items()}
    assert set(sec_for)==defs.keys()
    missing=references(asset)-defs_num.keys()
    assert not missing, missing
    asset_sizes={name:sections[s][0] for name,s in sec_for.items()}
    print(len(asset_sizes),"generated declarations",sum(asset_sizes.values()),"bytes")

    if mode=="discover":
        ref = checked_original(Path("orig/us/1ST_READ.BIN"), binaries()[0]["1ST_READ.BIN"])
        fake={name:0x8e000000+0x10000*i for i,name in enumerate(sec_for)}
        inv={addr:name for name,addr in fake.items()}
        assert all(n<0x10000 for n in asset_sizes.values())
        shape=place_split([asset],place_groups((fake[n],s) for n,s in sec_for.items()),root/"shape")
        assert len(shape)>0
        pos={name:entry["imports"]["_"+name] for name in roots}
        queue=deque(sorted(pos))
        while queue:
            name=queue.popleft()
            here=pos[name]; marker=fake[name]; size=asset_sizes[name]
            for i in range(0,size-3,4):
                word=int.from_bytes(bytes(shape.get(marker+i+j,0) for j in range(4)),"little")
                dependency=inv.get(word)
                if dependency is None:continue
                delta=here+i-base
                got=int.from_bytes(ref[delta:delta+4],"little")
                if not base<=got<base+len(ref):raise ValueError((name,dependency,hex(got)))
                if dependency in pos:
                    if pos[dependency]!=got:raise ValueError((dependency,hex(pos[dependency]),hex(got)))
                else:
                    pos[dependency]=got
                    queue.append(dependency)
        assert pos.keys()==sec_for.keys(),sorted(sec_for.keys()-pos.keys())
    else:
        pos = spec["placements"]

    asset_where=[(pos[n],sec_for[n]) for n in sec_for]
    if any(addr%sections[sec][1] for addr,sec in asset_where):
        asm=compile_c(p,Path("tools/shc-v5.1r03"))
        text=asm.read_bytes().decode("latin-1")
        pattern=r"(?m)^\s*\.SECTION\s+(DX\d+),DATA,ALIGN=4[ \t]*[\r]?\n"
        marks=list(re.finditer(pattern,text))
        prefix=text[:marks[0].start()]
        end=text.rfind(".END")
        end=text.rfind("\n",0,end)+1
        bodies={m[1]:text[m.end():marks[i+1].start() if i+1<len(marks) else end]
                for i,m in enumerate(marks)}
        if set(bodies)!=set(sections):raise ValueError((bodies.keys(),sections.keys()))
        out=[prefix]
        groups=[]
        end_at=-1
        for addr,sec in sorted(asset_where):
            aligned=addr&~3
            if not groups or aligned>=end_at:
                groups.append((aligned,sec))
                end_at=aligned
                out.append(f"        .SECTION {sec},DATA,ALIGN=4\n")
            if addr<end_at: raise ValueError((sec,hex(addr),hex(end_at)))
            if addr>end_at:out.append(f"        .RES.B {addr-end_at}\n")
            out.append(bodies[sec].rstrip()+"\n")
            end_at=addr+sections[sec][0]
        asm.write_bytes(("".join(out)+"        .END\n").encode("latin-1"))
        asset=assemble(asm)
        asset_where=groups
        print("placed assets in",len(groups),"aligned groups")

    imports={n[1:]:a for n,a in entry["imports"].items() if n[1:] not in pos}
    seed=link.define(root/"anchors.src",sorted((addr,n) for n,addr in imports.items()),[])
    where=[(addr,sec) for sec,(addr,size) in entry["sections"].items()]
    where.extend(asset_where)
    w=place_split([game,asset,seed],place_groups(where),root/"joint")
    got={}
    for name,size in asset_sizes.items():
        addr=pos[name]
        data=bytes(w.get(i,0) for i in range(addr,addr+size))
        got[name]=sha256(data).hexdigest()
        if mode=="discover" and data!=ref[addr-base:addr-base+size]:
            raise ValueError(f"{name} differs at {addr:#010x}")
    for sec,desired in entry["stored"].items():
        addr,size=entry["sections"][sec]
        data=bytes(w.get(i,0) for i in range(addr,addr+size))
        if sha256(data).hexdigest()!=desired:
            raise ValueError(f"{source} {sec} digest changed")
    if mode=="discover":
        proof.write_bytes((json.dumps({**spec, "placements": pos, "hashes": got}, indent=2, sort_keys=True) + "\n").encode())
    else:
        if got != spec["hashes"]:
            raise ValueError("generated model digests changed")
    total = sum(asset_sizes.values()) + sum(entry["sections"][s][1] for s in entry["stored"])
    print(f"{source}: {total} exact bytes in one link ({mode})")
    return {"game": game.as_posix(), "asset": asset.as_posix(), "asset_sizes": asset_sizes}



def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path)
    parser.add_argument("scratch", type=Path, help="new short directory under build/")
    parser.add_argument("--discover", type=Path, metavar="OUTPUT",
                        help="create a new manifest from verified reference placements")
    parser.add_argument("--inventory", type=Path, help="write compiled object paths and verified model sizes")
    parser.add_argument("--unit", default="smodels", help="unique SHC name for the generated model object")
    args = parser.parse_args()
    if not re.fullmatch(r"[A-Za-z][A-Za-z_0-9]{0,15}", args.unit):
        parser.error("unit must be a short identifier")
    root = args.scratch.resolve().relative_to(Path.cwd().resolve())
    if not root.is_relative_to("build") or root == Path("build"):
        parser.error("scratch must be a new directory under build/")
    if args.discover is not None and args.discover.exists():
        parser.error("discovery output already exists")
    root.mkdir(parents=True, exist_ok=False)
    linked = build(root, json.loads(args.manifest.read_text()), args.discover, args.unit)
    if args.inventory is not None:
        with args.inventory.open("x", encoding="utf-8") as f:
            json.dump(linked, f, indent=2, sort_keys=True)
            f.write("\n")


if __name__ == "__main__":
    main()




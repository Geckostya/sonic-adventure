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
    '''.format(success=sections['PSUCCESS'][0]-p)+emit(rows,p)+'''          .SECTION PSUCCESS,CODE,ALIGN=4
    '''+emit([(i,{}) for i in range(26,31)],sections['PSUCCESS'][0])+'''          .SECTION TPLIT,DATA,ALIGN=4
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
        ("V5", "L2", 0, ("_njStartVertexTexTransIntensH",)),
        ("V6", "L2", 0, ("_njStartModifier", "_njStartTransModifier", "_njEndModifier")),
        ("V7", "L2", 0, ("_njEndVertex",)),
    )
    literals = {"L0": group0, "L1": group1, "L2": group0[:7] + ("__nj_listtype_",),
                "L3": ("H'00030000", "H'81000000", "H'20000000", "H'81000040")}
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
            for line in emitted:
                codeword = line.partition(";")[0].rstrip()
                if not codeword.strip():
                    continue
                if match := loads.match(line):
                    label, offset, reg, word = match.groups()
                    if lookup(label, int(offset or 0)) != word or (word not in literals[pool] and not (pool == "L2" and word in literals["L3"])):
                        raise ValueError(f"{name}: unexpected compiler literal {label}+{offset}: {word}")
                    resolved_pool = pool if word in literals[pool] else "L3"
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


EXTRA_SDK_ROUTES = {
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


def build_extra_sdk(root, source, recipe):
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
        body = key + body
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
        context.write_bytes((header + "          .SECTION    P,CODE,ALIGN=32\n"
                             + "          .RES.W      14\n" + body).encode("latin-1"))
        return assemble_model_render(context)
    if patches:
        patched = root / "sdk_patched.src"
        subprocess.run(["build/shckit", "apply", *[v for patch in patches for v in ("-p", patch)],
                        "-o", str(patched), str(obj)], check=True)
        obj = patched
    return assemble(obj, "-sjis", "-private") if assembly else obj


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
            render = root / "model_sections.src"
            render.write_bytes(text.encode("latin-1"))
            game = assemble_model_render(render)
        else:
            if partial:
                text = model_point_loops(patched.read_text(encoding="latin-1"))
                patched = root / "point_loops.src"
                patched.write_bytes(text.encode("latin-1"))
            game = assemble(patched, "-sjis", "-private")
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
        game = compile_c(copy, Path("tools/shc-v5.1r03"), asm=False,
                         flags=("-double=float", "-size", "-macsave=0", "-extra=a=0" if recipe.endswith("-0") else "-extra=a=400"),
                         includes="sdk/include,sdk,src,build/gen/sdk,build/gen/src")
    elif recipe in EXTRA_SDK_ROUTES:
        game = build_extra_sdk(root, source, recipe)
    elif recipe in {"ninja-r03-km-pointer-prefix", "ninja-r03-km-parameter-headers", "ninja-r03-km-texture-number", "ninja-r03-km-cached-texture", "ninja-r03-km-intensity-headers"}:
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
        if recipe == "ninja-r03-km-intensity-headers":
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
            lines += [f"#pragma section U{i}", choices[0]]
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
        methods = list(re.finditer(r"(?ms)^(\w+)\s+(\w+)\([^;{}]*\)\s*\{.*?^\}", text))
        starts = [m for m in methods if m[2] == first]
        ends = [m for m in methods if m[2] == last]
        if len(starts) != 1 or len(ends) != 1 or starts[0].start() > ends[0].start():
            raise ValueError(f"{source}: function range is missing or ambiguous")
        preamble = "\n".join(re.findall(r"(?m)^#(?:include|define)\s+[^\n]+", text[:methods[0].start()]))
        unit = root / (first + ".c")
        unit.write_bytes((preamble + "\n" + text[starts[0].start():ends[0].end()] + "\n").encode())
        game = compile_c(unit, kits[spec["compiler"]], asm=False, flags=("-" + mode,))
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
        tables = select_sdk_tables(text, ("C", "D"))
        tables = tables[:tables.rindex("          .END")]
        code = ("          .SECTION    FBPAIR,CODE,ALIGN=32\n          .RES.W 11\n"
                + routine("fb_list_insert") + routine("fb_list_remove")
                + "          .SECTION    FBSORT,CODE,ALIGN=32\n" + routine("fb_list_sort")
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
        pools = dict(L1167="GdfsHeadPool", L1176="GdfsReadPool",
                     L1193="GdfsInfoPool", L601="GdfsIsoDescriptor")
        def place(name, kind, content, pad=False):
            return (f"          .SECTION    {name},{kind},ALIGN=4\n"
                    + ("          .RES.W 1\n" if pad else "")
                    + re.sub(r"\b(?:" + "|".join(pools) + r")\b",
                             lambda m: pools[m[0]], content))
        out = root / "gdfs_selected.src"
        parts = [
            place("GHEAD", "CODE", between("_gdFsGetLE4", "_gdFsGetStatG")),
            place("GSYNC", "CODE", between("_gdFsReadWG", "L671")),
            place("GINFO", "CODE", between("_gdFsDaGetInfoG", "_gdFsIsTrayOpenG"), True),
            place("GHPOOL", "DATA", "\n".join(between("L1167", "L1018").splitlines()[:5]) + "\n", True),
            place("GSPOOL", "DATA", "\n".join(between("L1176", "L681").splitlines()[:6]) + "\n", True),
            place("GIPOOL", "DATA", "\n".join(text[text.index("\nL1193:")+1:].splitlines()[:5]) + "\n"),
            place("GISO", "DATA", between("L601", "L597")),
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
        pool = re.findall(r"(?m)^L1028:[^\n]*\n([ \t]*\.DATA\.W[^\n]*)$", text[end:])
        if len(pool) != 1 or body.count("L1028") != 2:
            raise ValueError("GD file read-mask literal changed")
        body = body.replace("L1028", "SeekStatusMask")
        decl = "".join(f"          .EXPORT {n}\n" for n in entry["exports"])
        decl += "".join(f"          .IMPORT {n}\n" for n in entry["imports"])
        a = text.index("_gdFsGetErrStat:", end)
        status = text[a:text.index("          .END", a)]
        rd = status.index("_gdFsEntryRdEndFunc:")
        literals = status.index("L1029:", rd)
        trans = status.index("_gdFsEntryTrEndFunc:", literals)
        register = status[rd:literals]
        if register.count("L1029+2,R2") != 1:
            raise ValueError("GD file callback mask changed")
        # Move the existing stop-read pool before the registration routine;
        # both registration routines use the later copy of its IRQ mask.
        status = (status[:rd] + status[literals:trans]
                  + register.replace("L1029+2,R2", "L1030,R2") + status[trans:])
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
        text = select_sdk_tables(asm.read_text(encoding="latin-1"), ("C",))
        pattern = (r"(?m)^(\w+):[^\n]*\n[ \t]*\.SDATA[ \t]+\"(E12[^\"\n]*)\"\n"
                   r"[ \t]*\.DATA\.B[ \t]+H'00[ \t]*\n")
        candidates = list(re.finditer(pattern, text))
        if len(candidates) != 17:
            raise ValueError("audio renderer message inventory changed")
        wanted = set(entry["sections"])
        output = []
        for i, match in enumerate(candidates):
            name = f"MSG{i:02X}"
            if name in wanted:
                output.append(f"          .SECTION    {name},DATA,ALIGN=4\n" + match[0])
                wanted.remove(name)
        if wanted:
            raise ValueError(f"unknown audio renderer message sections: {wanted}")
        data = root / "audio_messages.src"
        data.write_bytes(("".join(output) + "          .END\n").encode("latin-1"))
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
        if not asm_source.is_relative_to(directory) or ".." in asm_source.parts or asm_source.suffix != ".src":
            raise ValueError(f"{source}: expected assembler source under {directory}")
        copy = root / asm_source.name
        copy.write_bytes(asm_source.read_bytes())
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
    inventory_exports = {}
    if recipe is not None:
        if recipe not in EXTRA_SDK_ROUTES and recipe not in {"ninja-r03-km-pointer-prefix", "ninja-r03-km-parameter-headers", "ninja-r03-km-texture-number", "ninja-r03-km-cached-texture", "ninja-r03-km-intensity-headers", "ninja-r10-lights-trim", "ninja-r10-lights-trim-native", "ninja-r03-lights-native-tail", "ninja-r32-asm", "ninja-r03-asm", "ninja-r03-sdk-model", "ninja-r03-point-loops", "ninja-r03-model-render-sections", "ninja-r32-motion-angle-block", "ninja-r32-motion-step-zero", "ninja-r10-lights", "ninja-r10-lights-prefix", "ninja-r03-camera-matrix", "ninja-r03-native-400", "ninja-r03-native-0", "ninja-r03-line2d-native", "ninja-r04-polygon", "texture-names-r03", "fog-editor-r03-layout", "fog-editor-r03-whole", "kamui-r03", "kamui-r31", "ninja-unit-matrix", "ninja-global-declarations", "ninja-function-range", "kamui-r31-native-bmp-helpers", "kamui-r31-framebuffer-lists", "kamui-r31-surface-flip", "kamui-r31-vtx-all", "shinobi-r03-timer", "shinobi-r03-driver-slices", "shinobi-r03-gdctl-tail", "shinobi-r03-settings-code", "shinobi-r03-vmsapi-us-bss", "shinobi-r03-native-0", "shinobi-r03-pstm", "shinobi-r03-gdfs-main", "shinobi-r03-gdfs-handle-reader", "shinobi-r03-mpapi-phases", "shinobi-r03-maple-info", "ninja-r03-pvm-reader-prefix", "sofdec-r03-audio-messages", "sofdec-r03-native", "runtime-us-setjmp", "shinobi-us-low-kcfg", "shinobi-src", "runtime-src", "game-src", "ninja-src", "shinobi-overlay-r26", "shinobi-vmsapi-r03-server", "shinobi-vmsphys-r03-size", "shinobi-vmscmd-r03-size", "kamui-r31-interrupt-prefix", "kamui-r31-texture-prefix", "kamui-r31-texture-suffix", "generated-r03-data", "fonts", "r03-cdata"}:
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

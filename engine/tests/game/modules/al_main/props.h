/* a Chao with a prop, which its behavior draws at a node of the Chao's pose,
 * and its tricks. include it after pet.h */

static Uint32 posed_node;
static Float dragged;
static int trick; /* the one the behavior may ask for */
static struct chao_motion_entry motions[4];
static NJS_MOTION prop_motion;
static NJS_OBJECT pet_model;

/* each node lies 1 up */
Bool pose_action(NJS_MATRIX *base, NJS_ACTION *action, Float frame, Uint32 node,
                 NJS_MATRIX *out)
{
    CHECK_PTR(base, &_unit_matrix_);
    CHECK_PTR(action->object, &pet_model);
    CHECK_PTR(action->motion, &prop_motion);
    CHECK_FLOAT(frame, 6.5F);
    posed_node = node;
    njUnitMatrix(out);
    njTranslate(out, 0.0F, 1.0F, 0.0F);
    return TRUE;
}

void alife_drag(struct task_work *work, struct alife_chao *chao, Float drag)
{
    dragged = drag;
}

Bool status_require_minimal(struct alife_chao *chao, int kind)
{
    CHECK_INT(kind, trick);
    minimal_asked++;
    return !untaught;
}

/* a Chao about to start behave, which asks for the trick kind */
static void begin(pet_behavior *behave, int kind)
{
    pet_begin();
    trick = kind;
    PET->submode = 0;
    PET->timer = 0;
    PET->ang.y = 0;
    pet.sound_timer = 0;
    memset(&pet.motion, 0, sizeof pet.motion);
    pet.motion.table = motions;
    pet.motion.current = 2;
    pet.motion.frame = 6.5F;
    motions[2].motion = &prop_motion;
    pet.shape.model = &pet_model;
    draws = minimal_asked = 0;
    dragged = 0.0F;
    stub_reset();
    DICE(0.5);
}

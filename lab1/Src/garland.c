#include "garland.h"

#include <stdbool.h>
#include <stdio.h>

enum { USER_MODE = 4, MAX_STEPS = 8, NORMAL_SPEED = 1000 };
typedef enum { GREEN_LED, YELLOW_LED, RED_LED, OFF } Color;

typedef struct {
    Color color;
    uint8_t brightness;
    bool fade;
    uint16_t duration;
} Step;

typedef struct {
    uint8_t count;
    Step steps[MAX_STEPS];
} Animation;

static const Animation presets[USER_MODE] = {
    {4, {{GREEN_LED, 100, true, 700}, {YELLOW_LED, 100, true, 700},
         {RED_LED, 100, true, 700}, {OFF, 0, true, 700}}},
    {4, {{RED_LED, 100, true, 250}, {OFF, 0, true, 500},
         {GREEN_LED, 100, true, 250}, {OFF, 0, true, 500}}},
    {3, {{YELLOW_LED, 80, true, 1300}, {RED_LED, 40, true, 500},
         {OFF, 0, true, 300}}},
    {5, {{GREEN_LED, 35, true, 500}, {YELLOW_LED, 100, false, 200},
         {RED_LED, 75, true, 900}, {YELLOW_LED, 30, true, 400},
         {OFF, 0, true, 400}}},
};
static const Animation default_user = {
    3, {{GREEN_LED, 60, true, 500}, {RED_LED, 60, true, 500}, {OFF, 0, true, 500}}
};
static const char *const colors[] = {"green", "yellow", "red", "off"};

static Animation user_animation, draft;
static Step pending;
static bool editing, saw_cr, first_cycle;
static unsigned mode, speed;
static uint32_t previous_tick, position;

static const Animation *active_animation(void)
{
    return mode == USER_MODE ? &user_animation : &presets[mode];
}

static void restart(void)
{
    position = 0;
    first_cycle = true;
}

void garland_init(uint32_t now)
{
    mode = 0;
    speed = NORMAL_SPEED;
    previous_tick = now;
    editing = false;
    saw_cr = false;
    user_animation = default_user;
    restart();
}

static int level(const Step *step, unsigned color)
{
    return step->color == (Color)color ? step->brightness * (GARLAND_FULL / 100) : 0;
}

void garland_update(uint32_t now, uint16_t levels[GARLAND_COLORS])
{
    const Animation *animation = active_animation();
    uint32_t elapsed = now - previous_tick;
    previous_tick = now;

    if (elapsed != 0) {
        uint32_t cycle = 0;
        for (unsigned i = 0; i < animation->count; ++i)
            cycle += (uint32_t)animation->steps[i].duration * NORMAL_SPEED;

        /* Use scaled milliseconds so fractional speed carries across updates. */
        uint64_t advanced = position + (uint64_t)elapsed * speed;
        if (advanced >= cycle) {
            first_cycle = false;
            advanced %= cycle;
        }
        position = (uint32_t)advanced;
    }

    uint32_t offset = position;
    unsigned index = 0;
    uint32_t duration = (uint32_t)animation->steps[index].duration * NORMAL_SPEED;
    while (offset >= duration) {
        offset -= duration;
        ++index;
        duration = (uint32_t)animation->steps[index].duration * NORMAL_SPEED;
    }

    const Step *current = &animation->steps[index];
    const Step *previous = &animation->steps[index == 0 ? animation->count - 1U : index - 1U];
    for (unsigned color = 0; color < GARLAND_COLORS; ++color) {
        int target = level(current, color);
        int start = index == 0 && first_cycle ? 0 : level(previous, color);
        if (current->fade)
            target = start + (int)((int64_t)(target - start) * offset / duration);
        levels[color] = (uint16_t)target;
    }
}

static void reset_pending(void)
{
    pending = (Step){GREEN_LED, 100, true, 500};
}

static const char *edit_key(char key)
{
    switch (key) {
    case 'g': pending.color = GREEN_LED; break;
    case 'y': pending.color = YELLOW_LED; break;
    case 'r': pending.color = RED_LED; break;
    case 'o': pending.color = OFF; break;
    case '+':
        if (pending.brightness < 100)
            pending.brightness += 10;
        break;
    case '-':
        if (pending.brightness > 0)
            pending.brightness -= 10;
        break;
    case ']':
        if (pending.duration < 5000)
            pending.duration += 100;
        break;
    case '[':
        if (pending.duration > 100)
            pending.duration -= 100;
        break;
    case 'f': pending.fade = !pending.fade; break;
    case 'a':
        if (draft.count == MAX_STEPS)
            return "Sequence full";
        draft.steps[draft.count++] = pending;
        reset_pending();
        return "Step added";
    case 's': {
        unsigned used = 0;
        for (unsigned i = 0; i < draft.count; ++i) {
            const Step *step = &draft.steps[i];
            if (step->color != OFF && step->brightness != 0)
                used |= 1U << step->color;
        }
        if ((used & (used - 1U)) == 0)
            return "Add steps with at least two lit colors";
        user_animation = draft;
        editing = false;
        mode = USER_MODE;
        restart();
        return "Saved";
    }
    case 'q':
        editing = false;
        return "Cancelled";
    default: return "Unknown key";
    }
    return "OK";
}

static unsigned mode_reply(char *reply, const char *status)
{
    return (unsigned)snprintf(reply, GARLAND_REPLY_SIZE, "%s | Mode %u (%s) | speed %u.%u%%\r\n",
        status, mode + 1, mode == USER_MODE ? "user" : "preset", speed / 10, speed % 10);
}

unsigned garland_key(char key, char reply[GARLAND_REPLY_SIZE])
{
    bool enter = key == '\r' || key == '\n';
    bool trailing_lf = key == '\n' && saw_cr;
    saw_cr = key == '\r';
    if (trailing_lf)
        return 0;

    const char *status = "OK";
    if (enter && !editing) {
        editing = true;
        draft.count = 0;
        reset_pending();
        status = "Edit";
    } else if (editing) {
        status = edit_key(key);
    } else {
        switch (key) {
        case '1':
            mode = (mode + 1) % (USER_MODE + 1);
            restart();
            break;
        case '2':
            mode = (mode + USER_MODE) % (USER_MODE + 1);
            restart();
            break;
        case '3':
            speed = (speed * 11 + 5) / 10;
            if (speed > 10000)
                speed = 10000;
            break;
        case '4':
            speed = (speed * 9 + 5) / 10;
            if (speed < 100)
                speed = 100;
            break;
        case '5': {
            unsigned length = mode_reply(reply, "Saved user sequence");
            for (unsigned i = 0; i < user_animation.count; ++i) {
                const Step *step = &user_animation.steps[i];
                length += (unsigned)snprintf(reply + length, GARLAND_REPLY_SIZE - length,
                    "%u %s %u%% %u ms %s\r\n", i + 1, colors[step->color],
                    step->color == OFF ? 0U : (unsigned)step->brightness,
                    (unsigned)step->duration, step->fade ? "fade" : "hold");
            }
            return length;
        }
        default: status = "Unknown key"; break;
        }
    }

    if (editing)
        return (unsigned)snprintf(reply, GARLAND_REPLY_SIZE,
            "%s | Edit %u/%u: %s %u%% %u ms %s\r\n"
            "g/y/r/o=color +/-=brightness [/]=time f=fade a=add s=save q=cancel\r\n",
            status, (unsigned)draft.count, (unsigned)MAX_STEPS, colors[pending.color],
            pending.color == OFF ? 0U : (unsigned)pending.brightness,
            (unsigned)pending.duration, pending.fade ? "fade" : "hold");
    return mode_reply(reply, status);
}

#include "keyboard.h"
#include "../kernel/arch/i386/idt.h"
#include "../kernel/arch/i386/pic.h"

#define KB_DATA_PORT 0x60
#define KB_BUF_SIZE  256

static u16 kb_buffer[KB_BUF_SIZE];
static volatile u32 kb_head;
static volatile u32 kb_tail;
static bool shift_held;
static bool ctrl_held;
static bool extended;

// CP437 codes for French accented characters
#define CH_EACUTE  0x82  // é
#define CH_EGRAVE  0x8A  // è
#define CH_CCEDIL  0x87  // ç
#define CH_AGRAVE  0x85  // à
#define CH_UGRAVE  0x97  // ù

// French AZERTY layout - unshifted
static const u8 scancode_azerty[128] = {
    0, 0x1B,
    '&',        // 0x02: &
    CH_EACUTE,  // 0x03: é
    '"',        // 0x04: "
    '\'',       // 0x05: '
    '(',        // 0x06: (
    '-',        // 0x07: -
    CH_EGRAVE,  // 0x08: è
    '_',        // 0x09: _
    CH_CCEDIL,  // 0x0A: ç
    CH_AGRAVE,  // 0x0B: à
    ')',        // 0x0C: )
    '=',        // 0x0D: =
    '\b', '\t',
    'a','z','e','r','t','y','u','i','o','p',  // 0x10-0x19
    '^', '$',   // 0x1A-0x1B
    '\n', 0,    // 0x1C-0x1D (enter, lctrl)
    'q','s','d','f','g','h','j','k','l','m',  // 0x1E-0x27
    CH_UGRAVE,  // 0x28: ù
    0,          // 0x29: ² (skip)
    0,          // 0x2A: lshift
    '*',        // 0x2B: *
    'w','x','c','v','b','n',                  // 0x2C-0x31
    ',',        // 0x32: ,
    ';',        // 0x33: ;
    ':',        // 0x34: :
    '!',        // 0x35: !
    0, '*', 0, ' ', 0,  // 0x36-0x3A (rshift, kp*, lalt, space, capslock)
    0,0,0,0,0,0,0,0,0,0, 0, 0,  // F1-F12, etc
    0,0,0,'-', 0,0,0,'+', 0,0,0,0,0, 0,0,0, 0,0
};

// French AZERTY layout - shifted
static const u8 scancode_azerty_shift[128] = {
    0, 0x1B,
    '1',        // 0x02: 1
    '2',        // 0x03: 2
    '3',        // 0x04: 3
    '4',        // 0x05: 4
    '5',        // 0x06: 5
    '6',        // 0x07: 6
    '7',        // 0x08: 7
    '8',        // 0x09: 8
    '9',        // 0x0A: 9
    '0',        // 0x0B: 0
    0,          // 0x0C: ° (skip)
    '+',        // 0x0D: +
    '\b', '\t',
    'A','Z','E','R','T','Y','U','I','O','P',  // 0x10-0x19
    0, 0,       // 0x1A-0x1B: ¨ £ (skip)
    '\n', 0,    // 0x1C-0x1D
    'Q','S','D','F','G','H','J','K','L','M',  // 0x1E-0x27
    '%',        // 0x28: %
    '~',        // 0x29: ~
    0,          // 0x2A: lshift
    0,          // 0x2B: µ (skip)
    'W','X','C','V','B','N',                  // 0x2C-0x31
    '?',        // 0x32: ?
    '.',        // 0x33: .
    '/',        // 0x34: /
    0,          // 0x35: § (skip)
    0, '*', 0, ' ', 0,
    0,0,0,0,0,0,0,0,0,0, 0, 0,
    0,0,0,'-', 0,0,0,'+', 0,0,0,0,0, 0,0,0, 0,0
};

static void kb_push(u16 key) {
    u32 next = (kb_head + 1) % KB_BUF_SIZE;
    if (next != kb_tail) {
        kb_buffer[kb_head] = key;
        kb_head = next;
    }
}

static void kb_irq_handler(ISRContext *ctx) {
    (void)ctx;
    u8 sc = inb(KB_DATA_PORT);

    if (sc == 0xE0) {
        extended = true;
        return;
    }

    bool released = sc & 0x80;
    sc &= 0x7F;

    if (extended) {
        extended = false;
        if (!released) {
            switch (sc) {
            case 0x48: kb_push(KEY_UP);     return;
            case 0x50: kb_push(KEY_DOWN);   return;
            case 0x4B: kb_push(KEY_LEFT);   return;
            case 0x4D: kb_push(KEY_RIGHT);  return;
            case 0x47: kb_push(KEY_HOME);   return;
            case 0x4F: kb_push(KEY_END);    return;
            case 0x49: kb_push(KEY_PGUP);   return;
            case 0x51: kb_push(KEY_PGDN);   return;
            case 0x53: kb_push(KEY_DELETE);  return;
            case 0x52: kb_push(KEY_INSERT);  return;
            }
        }
        return;
    }

    if (sc == 0x2A || sc == 0x36) {
        shift_held = !released;
        return;
    }
    if (sc == 0x1D) {
        ctrl_held = !released;
        return;
    }

    if (released) return;

    if (ctrl_held) {
        u8 c = scancode_azerty[sc];
        if (c >= 'a' && c <= 'z')
            kb_push(c - 'a' + 1);
        return;
    }

    const u8 *table = shift_held ? scancode_azerty_shift : scancode_azerty;
    u8 c = table[sc];
    if (c)
        kb_push((u16)c);
}

void keyboard_init(void) {
    kb_head = 0;
    kb_tail = 0;
    shift_held = false;
    ctrl_held = false;
    extended = false;

    irq_register(1, kb_irq_handler);
    pic_clear_mask(1);
}

bool keyboard_has_key(void) {
    return kb_head != kb_tail;
}

u16 keyboard_getchar(void) {
    while (kb_head == kb_tail)
        __asm__ volatile("hlt");

    u16 key = kb_buffer[kb_tail];
    kb_tail = (kb_tail + 1) % KB_BUF_SIZE;
    return key;
}

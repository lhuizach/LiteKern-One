#include "kernel.h"
#include "arch/i386/gdt.h"
#include "arch/i386/idt.h"
#include "arch/i386/pic.h"
#include "mm/pmm.h"
#include "mm/vmm.h"
#include "../drivers/vga.h"
#include "../drivers/keyboard.h"
#include "../drivers/pit.h"
#include "../drivers/ramdisk.h"
#include "../drivers/mouse.h"
#include "../fs/fat32.h"
#include "../lib/string.h"

extern void kprintf(const char *fmt, ...);
extern void editor_run(const char *filename);

void kmain(BootInfo *info) {
    gdt_init();
    pic_init();
    idt_init();

    vga_init();
    vga_clear();
    vga_set_color(VGA_LGREEN, VGA_BLACK);
    kprintf("LiteKern v0.1 (i386)\n");
    vga_set_color(VGA_LGRAY, VGA_BLACK);

    if (info->magic != 0xB007B007) {
        vga_set_color(VGA_LRED, VGA_BLACK);
        kprintf("Bad boot magic: 0x%x\n", info->magic);
        hang();
    }

    E820Entry *e820 = (E820Entry *)phys_to_virt(info->e820_addr);
    pmm_init(e820, info->e820_count);
    vmm_init();

    kprintf("Memory: %u KB free / %u KB total\n",
            pmm_free_memory() / 1024,
            pmm_total_memory() / 1024);

    pit_init();
    keyboard_init();
    mouse_init();

    sti_cpu();

    kprintf("Timer, keyboard and mouse initialized\n");

    ramdisk_init(info->ramdisk_addr, info->ramdisk_sectors, 2048);
    kprintf("Ramdisk at 0x%x (%u sectors)\n",
            info->ramdisk_addr, info->ramdisk_sectors);

    if (!fat32_init(2048)) {
        vga_set_color(VGA_LRED, VGA_BLACK);
        kprintf("FAT32 init failed\n");
        hang();
    }
    kprintf("FAT32 filesystem mounted\n");

    FAT32Info *fi = fat32_get_info();
    FAT32DirEntry entries[32];
    u32 count = 0;
    if (fat32_list_dir(fi->root_cluster, entries, &count, 32)) {
        kprintf("Root directory (%u entries):\n", count);
        for (u32 i = 0; i < count; i++) {
            if (entries[i].attr & FAT32_ATTR_VOLUME) continue;

            char name[13];
            memcpy(name, entries[i].name, 11);
            name[11] = 0;
            kprintf("  %s  %u bytes\n", name, entries[i].file_size);
        }
    }

    kprintf("\nType 'edit' to open text editor, or 'edit <file>' to edit a file.\n");
    kprintf("> ");

    char cmd[128];
    int cmd_pos = 0;

    for (;;) {
        u16 key = keyboard_getchar();

        if (key == '\n' || key == KEY_ENTER) {
            cmd[cmd_pos] = 0;
            vga_putchar('\n');

            if (strncmp(cmd, "edit", 4) == 0) {
                const char *arg = cmd + 4;
                while (*arg == ' ') arg++;
                vga_clear();
                editor_run(*arg ? arg : "untitled.txt");
                vga_clear();
                kprintf("> ");
            } else if (strcmp(cmd, "cls") == 0 || strcmp(cmd, "clear") == 0) {
                vga_clear();
                kprintf("> ");
            } else if (strcmp(cmd, "mem") == 0) {
                kprintf("Free: %u KB / Total: %u KB\n",
                        pmm_free_memory() / 1024,
                        pmm_total_memory() / 1024);
                kprintf("> ");
            } else if (strcmp(cmd, "ls") == 0) {
                count = 0;
                if (fat32_list_dir(fi->root_cluster, entries, &count, 32)) {
                    for (u32 i = 0; i < count; i++) {
                        if (entries[i].attr & FAT32_ATTR_VOLUME) continue;
                        char name[13];
                        memcpy(name, entries[i].name, 11);
                        name[11] = 0;
                        char *dir = (entries[i].attr & FAT32_ATTR_DIRECTORY) ? "<DIR>" : "     ";
                        kprintf("  %s %s %u\n", name, dir, entries[i].file_size);
                    }
                }
                kprintf("> ");
            } else if (strcmp(cmd, "mouse") == 0) {
                MouseState ms = mouse_get_state();
                kprintf("Mouse: x=%d y=%d L=%d R=%d M=%d\n",
                        ms.x, ms.y, ms.left, ms.right, ms.middle);
                kprintf("> ");
            } else if (strcmp(cmd, "help") == 0) {
                kprintf("Commands: edit [file], ls, mem, mouse, cls, help, halt\n");
                kprintf("> ");
            } else if (strcmp(cmd, "halt") == 0) {
                kprintf("System halted.\n");
                hang();
            } else if (cmd_pos > 0) {
                kprintf("Unknown command: %s\n", cmd);
                kprintf("> ");
            } else {
                kprintf("> ");
            }
            cmd_pos = 0;
        } else if (key == '\b' || key == KEY_BACKSPACE) {
            if (cmd_pos > 0) {
                cmd_pos--;
                vga_putchar('\b');
            }
        } else if (key >= 0x20 && key <= 0xFF && cmd_pos < 126) {
            cmd[cmd_pos++] = (char)key;
            vga_putchar((char)key);
        }
    }
}

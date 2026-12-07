#include "shared.h"
#include "gamepad.h"
#include <libretro.h>

static bool is_md(void)
{
    return (system_hw & SYSTEM_PBC) == SYSTEM_MD;
}

size_t tico_netplay_sram_size(void)
{
    return sram.on ? 0x10000 : 0;
}

/* The ordinary state loader resets the controller latch and the bus refresh phase.
 * Keep them in the network snapshot without changing the on-disk state format. */
size_t tico_netplay_extra_size(void)
{
    return tico_netplay_pad_state_size() + sizeof(m68k.refresh_cycles) + sizeof(odd_frame) + sizeof(v_counter);
}

void tico_netplay_read_extra(uint8 *state)
{
    tico_netplay_read_pad_state(state);
    state += tico_netplay_pad_state_size();
    memcpy(state, &m68k.refresh_cycles, sizeof(m68k.refresh_cycles));
    state += sizeof(m68k.refresh_cycles);
    *state++ = odd_frame;
    memcpy(state, &v_counter, sizeof(v_counter));
}

void tico_netplay_write_extra(const uint8 *state)
{
    tico_netplay_write_pad_state(state);
    state += tico_netplay_pad_state_size();
    memcpy(&m68k.refresh_cycles, state, sizeof(m68k.refresh_cycles));
    state += sizeof(m68k.refresh_cycles);
    odd_frame = *state++;
    memcpy(&v_counter, state, sizeof(v_counter));
}

bool tico_work_ram(unsigned region, const uint8_t **data, size_t *size, uint32_t *address, uint32_t *bank)
{
    if (region) return false;
    *bank = 0;
    if (is_md()) {
        // The CPU core stores each 68000 word in host byte order.
        static uint8_t bus_order[sizeof(work_ram)];
        for (unsigned i = 0; i < sizeof(work_ram); ++i) bus_order[i] = READ_BYTE(work_ram, i);
        *address = 0xFF0000;
        *size = sizeof(work_ram);
        *data = bus_order;
    } else {
        *address = 0xC000;
        *data = work_ram;
        const size_t available = retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM);
        *size = available < 0x2000 ? available : 0x2000;
    }
    return *size > 0;
}

bool tico_write_work_ram(uint32_t address, uint32_t bank, unsigned width, uint32_t value)
{
    const bool md = is_md();
    const uint32_t base = md ? 0xFF0000 : 0xC000;
    size_t size = retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM);
    if (!md && size > 0x2000) size = 0x2000;
    if (bank || (width != 1 && width != 2 && width != 4) || address < base ||
        width > size || address - base > size - width) return false;
    for (unsigned i = 0; i < width; ++i) {
        const uint8_t byte = (uint8_t)(value >> (8 * (md ? width - 1 - i : i)));
        if (md) { WRITE_BYTE(work_ram, address - base + i, byte); }
        else work_ram[address - base + i] = byte;
    }
    return true;
}

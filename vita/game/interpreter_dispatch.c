/* Compatibility build: the real framework interpreter executes the ROM.
 * Empty AOT dispatch is intentional, never a fake implementation of game code.
 * Private AOT builds use the actual generated dispatch instead. */
#include "cpu_state.h"
const DispatchEntry g_dispatch_table[]={{0xffffffffu,{NULL,NULL,NULL,NULL},0}};
const unsigned g_dispatch_table_count=0;
const RamRoutineGuard g_ram_routine_guards[]={{0xffffffffu,0,0}};
const unsigned g_ram_routine_guard_count=1;

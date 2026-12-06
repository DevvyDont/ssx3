// pc/net/procmem.h: the process's memory, for the online gates (round N3D; notes/online/ROLLBACK.md section 14). Host
// build only.
#ifndef PC_NET_PROCMEM_H
#define PC_NET_PROCMEM_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Writes a line on the process's memory into @p buf (@p cap bytes): the peak working set, the peak private bytes and
 * the address space in use with its top (Windows); the peak resident set and address space (Linux).
 */
void PcProcMemLine(char* buf, int cap);

#ifdef __cplusplus
}
#endif

#endif // PC_NET_PROCMEM_H

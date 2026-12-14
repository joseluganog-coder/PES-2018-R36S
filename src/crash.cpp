/*
 * Fault reporting for the loaded module. See crash.h.
 *
 * The module is mapped at a base the loader chooses at runtime and it is not a
 * file the debugger can open anyway - it lives inside the user's APK. So the
 * one thing worth printing is the faulting PC *relative to the module's text*,
 * which is directly usable:
 *
 *     unzip -p minigore2.apk lib/armeabi-v7a/libminigore2.so > /tmp/g.so
 *     arm-linux-gnueabihf-objdump -d --start-address=0x<off-0x20> \
 *         --stop-address=0x<off+0x20> /tmp/g.so
 *
 * Everything below runs inside a signal handler on whichever thread faulted,
 * so it uses write(2) and hand-rolled hex only: no printf, no malloc, no
 * locks. After reporting it restores the default action and re-raises, so the
 * process still dies exactly as it would have.
 */
#include "crash.h"

#include <signal.h>
#include <fcntl.h>
#include <string.h>
#include <ucontext.h>
#include <unistd.h>

static uintptr_t   g_text_base = 0;
static size_t      g_text_size = 0;
static uintptr_t g_module_base = 0;
static const char *g_soname    = "module";

static void put(const char *s)
{
    ssize_t n = write(2, s, strlen(s));
    (void)n;
}

static void put_hex(uintptr_t v)
{
    char buf[10] = { '0', 'x' };
    for (int i = 0; i < 8; i++)
        buf[9 - i] = "0123456789abcdef"[(v >> (4 * i)) & 0xf];
    ssize_t n = write(2, buf, sizeof(buf));
    (void)n;
}

/* One register, plus where it lands inside the module if it lands there. */
static void put_reg(const char *name, uintptr_t v)
{
    put("       ");
    put(name);
    put(" = ");
    put_hex(v);
    if (g_text_size && v >= g_text_base && v < g_text_base + g_text_size) {
        put("  (");
        put(g_soname);
        put("+");
        put_hex(v - g_module_base);
        put(")");
    }
    put("\n");
}

static const char *signal_name(int sig)
{
    switch (sig) {
    case SIGSEGV: return "SIGSEGV";
    case SIGBUS:  return "SIGBUS";
    case SIGILL:  return "SIGILL";
    case SIGFPE:  return "SIGFPE";
    default:      return "signal";
    }
}

static void on_fault(int sig, siginfo_t *si, void *ucontext)
{
    const ucontext_t *uc = (const ucontext_t *)ucontext;

    put("\nFATAL: ");
    put(signal_name(sig));
    put(" at ");
    put_hex((uintptr_t)(si ? si->si_addr : 0));
    put(" code=");
    put_hex((uintptr_t)(si ? si->si_code : 0));
    put("\n");

    if (uc) {
        const mcontext_t *m = &uc->uc_mcontext;
        put_reg("pc", m->arm_pc);
        put_reg("lr", m->arm_lr);
        put_reg("sp", m->arm_sp);
        put_reg("r0", m->arm_r0);
        put_reg("r1", m->arm_r1);
        put_reg("r2", m->arm_r2);
        put_reg("r3", m->arm_r3);
        put_reg("r4", m->arm_r4);
        put_reg("r5", m->arm_r5);
        put_reg("r6", m->arm_r6);
        put_reg("r7", m->arm_r7);
        put_reg("r8", m->arm_r8);
        put_reg("r9", m->arm_r9);
        put_reg("r10", m->arm_r10);
        put_reg("fp", m->arm_fp);
        put_reg("ip", m->arm_ip);
        put_reg("cpsr", m->arm_cpsr);
    }

    // Dump mappings using async-signal-safe syscalls for host and guest PC lookup.
    int fd = open("/proc/self/maps", O_RDONLY);
    if (fd >= 0) {
        put("===== CRASH MAPS =====\n");
        char buf[1024]; ssize_t n;
        while ((n = read(fd, buf, sizeof(buf))) > 0) {
            ssize_t ignored = write(2, buf, (size_t)n); (void)ignored;
        }
        close(fd);
    }
    put("       module text at ");
    put_hex(g_text_base);
    put("\n");

    /* Die the way we would have died without this handler. */
    struct sigaction dfl;
    memset(&dfl, 0, sizeof(dfl));
    dfl.sa_handler = SIG_DFL;
    sigaction(sig, &dfl, NULL);
    raise(sig);
}

extern "C" void crash_report_init(so_module *mod, const char *soname)
{
    if (mod) {
        g_module_base = mod->base;
        g_text_base = mod->text_base;
        g_text_size = mod->text_size;
    }
    if (soname)
        g_soname = soname;

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = on_fault;
    sa.sa_flags     = SA_SIGINFO;
    sigemptyset(&sa.sa_mask);

    sigaction(SIGSEGV, &sa, NULL);
    sigaction(SIGBUS,  &sa, NULL);
    sigaction(SIGILL,  &sa, NULL);
    sigaction(SIGFPE,  &sa, NULL);
}

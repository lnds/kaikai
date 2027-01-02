/* The components of a returned tuple beside the first, which travels as the
 * result. The callee stores them and returns; the caller takes them before it
 * does anything else, so no fiber switch separates the two.
 *
 * The slots are thread-local, so only these two functions name them: a frame
 * that spans a park must not hold their address. */

#ifndef KAI_RET_REGS_H
#define KAI_RET_REGS_H

#define KAI_RET_REGS 3

#if defined(KAI_SEPARATE_COMPILATION)
extern KAI_TLS KaiValue *kai_ret_regs[KAI_RET_REGS];
#  if defined(KAI_RUNTIME_OWNER)
KAI_TLS KaiValue *kai_ret_regs[KAI_RET_REGS];
#  endif
#else
static KAI_TLS KaiValue *kai_ret_regs[KAI_RET_REGS];
#endif

KAI_SCHED_FN __attribute__((noinline, unused)) void kai_ret_store(int i, KaiValue *v)
#if KAI_SCHED_DECL_ONLY
;
#else
{
    kai_ret_regs[i] = v;
}
#endif

KAI_SCHED_FN __attribute__((noinline, unused)) KaiValue *kai_ret_load(int i)
#if KAI_SCHED_DECL_ONLY
;
#else
{
    return kai_ret_regs[i];
}
#endif

#endif

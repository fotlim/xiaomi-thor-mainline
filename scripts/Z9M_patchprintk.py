#!/usr/bin/env python3
"""Hack: always finalize the printk record.

In vprintk_store(), a message without a trailing newline is submitted with
prb_commit() (not prb_final_commit()), which leaves the record "open" so that
a following LOG_CONT message can be appended to it.  prb_next_finalized_seq()
therefore does not advance, and every reader (/dev/kmsg, /proc/kmsg) waits
forever behind that open record.

On this device there is apparently exactly one such message early in boot
(right after the simpledrm fb0 registration, ~0.21 s), and nothing ever closes
it -- so the whole kernel log becomes unreadable while the kernel keeps running.

Make both paths use prb_final_commit().  Multi-line messages then show up as
separate records instead of being merged, which is a fine trade for getting the
log back.
"""
import sys

PATH = '/mnt/f/thor/work/kernels/linux-6.14/kernel/printk/printk.c'

OLD_A = '''			if (flags & LOG_NEWLINE) {
				r.info->flags |= LOG_NEWLINE;
				prb_final_commit(&e);
			} else {
				prb_commit(&e);
			}'''

NEW_A = '''			/* THOR: always finalize, see the note at the bottom */
			if (flags & LOG_NEWLINE)
				r.info->flags |= LOG_NEWLINE;
			prb_final_commit(&e);'''

OLD_B = '''	/* A message without a trailing newline can be continued. */
	if (!(flags & LOG_NEWLINE))
		prb_commit(&e);
	else
		prb_final_commit(&e);'''

NEW_B = '''	/*
	 * THOR: always finalize.  A non-final prb_commit() leaves the record
	 * open, prb_next_finalized_seq() never advances, and every reader
	 * (both /dev/kmsg and /proc/kmsg) then blocks forever behind it.  That
	 * is exactly what happens here ~0.21 s into boot.  Continuation of
	 * multi-line messages turns into separate records; acceptable.
	 */
	prb_final_commit(&e);'''


def main():
    s = open(PATH).read()
    n = 0
    if OLD_A in s:
        s = s.replace(OLD_A, NEW_A)
        n += 1
        print('  patched LOG_CONT path')
    else:
        print('  LOG_CONT path not found')
    if OLD_B in s:
        s = s.replace(OLD_B, NEW_B)
        n += 1
        print('  patched main path')
    else:
        print('  main path not found')
    if n:
        open(PATH, 'w').write(s)
        print('  updated', PATH)
    return 0 if n == 2 else 1


sys.exit(main())
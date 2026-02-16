/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2003, Steven G. Kargl
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice unmodified, this list of conditions, and the following
 *    disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
 * NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "math.h"
#include "math_private.h"

float
roundf(float x)
{
        uint32_t hx, ix, sign;
        int e;

        GET_FLOAT_WORD(hx, x);
        sign = hx & 0x80000000;
        ix = hx & 0x7fffffff;

        if (ix >= 0x4b000000)
        return (ix > 0x7f800000) ? (x + x) : x;

        e = (ix >> 23) - 127;

        /* |x| < 0.5: return ±0 */
        if (e < -1) {
                SET_FLOAT_WORD(x, sign);
                return x;
        }

        /* |x| in [0.5, 1): return ±1 */
        if (e < 0) {
                SET_FLOAT_WORD(x, sign | 0x3f800000);
                return x;
        }

        /* 1 <= |x| < 2^23: truncate and add 0.5 based on fraction */
        uint32_t mask = 0x007fffff >> e;

        /* If no fractional bits, already integer */
        if ((ix & mask) == 0)
                return x;

        /* Add 0.5 in the correct bit position */
        hx += 0x00400000 >> e;
        hx &= ~mask;

        SET_FLOAT_WORD(x, hx);
        return x;
}

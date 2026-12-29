"""interpretador minimo do processador do PS1, para rodar uma funcao original da biblioteca e comparar com a do kit. As contas do GTE sao as de gte/gte64.c, ja conferidas a parte.
So para os testes, no computador: nada disto vai para a ROM."""
import ctypes, struct
class R3000:
    def __init__(s, exe, lib):
        d = open(exe, 'rb').read(); s.pc0, _, s.b, n = struct.unpack_from('<4I', d, 16); s.m = bytearray(0x200000); s.sp = bytearray(1024); s.m[s.b & 0x1FFFFF:(s.b & 0x1FFFFF) + n] = d[2048:2048 + n]; s.l = ctypes.CDLL(lib)
        for f in ('t_mtc', 't_ctc'): getattr(s.l, f).argtypes = [ctypes.c_int, ctypes.c_uint32]
        for f in ('t_mfc', 't_cfc'): getattr(s.l, f).restype = ctypes.c_uint32
        s.l.t_op.argtypes = [ctypes.c_uint32]
    def mem(s, a): return (s.sp, a & 0x3FF) if a >> 20 == 0x1F8 else (s.m, a & 0x1FFFFF)
    def r(s, f, a): m, o = s.mem(a); return struct.unpack_from('<' + f, m, o)[0]
    def w(s, f, a, v): m, o = s.mem(a); struct.pack_into('<' + f, m, o, v & {'I': 0xFFFFFFFF, 'H': 0xFFFF, 'B': 255}[f])
    def call(s, f, *a, lim=100000):
        R = [0] * 32; R[4:4 + len(a[:4])] = [x & 0xFFFFFFFF for x in a[:4]]; R[29] = 0x801FF000; R[31] = 0xDEAD0000; R[28] = 0x80094680; hi = lo = 0; pc = f; nx = pc + 4; sg = lambda v: (v & 0xFFFFFFFF ^ 0x80000000) - 0x80000000
        for i, x in enumerate(a[4:]): s.w('I', R[29] + 16 + i * 4, x)
        while pc != 0xDEAD0000:
            lim -= 1; assert lim, 'nao terminou'
            i = s.r('I', pc); pc, nx = nx, nx + 4; op, rs, rt, rd, sa, fn = i >> 26, i >> 21 & 31, i >> 16 & 31, i >> 11 & 31, i >> 6 & 31, i & 63; im = (i & 0xFFFF ^ 0x8000) - 0x8000; A, B = R[rs], R[rt]; br = pc + im * 4 & 0xFFFFFFFF
            if op == 0:
                if fn == 8: nx = A
                elif fn == 9: R[rd] = nx; nx = A
                elif fn in (24, 25): p = sg(A) * sg(B) if fn == 24 else A * B; lo = p & 0xFFFFFFFF; hi = p >> 32 & 0xFFFFFFFF
                elif fn == 26: a, b = sg(A), sg(B); q = 0 if b == 0 else int(abs(a) // abs(b)) * (1 if (a < 0) == (b < 0) else -1); lo, hi = (q & 0xFFFFFFFF, a - q * b & 0xFFFFFFFF) if b else (1 if a < 0 else 0xFFFFFFFF, A)
                elif fn == 27: lo, hi = (A // B, A % B) if B else (0xFFFFFFFF, A)
                elif fn == 13: raise RuntimeError('break em %08x' % (pc - 4))
                else: R[rd] = {0: lambda: B << sa, 2: lambda: B >> sa, 3: lambda: sg(B) >> sa, 4: lambda: B << (A & 31), 6: lambda: B >> (A & 31), 7: lambda: sg(B) >> (A & 31), 16: lambda: hi, 18: lambda: lo, 32: lambda: A + B, 33: lambda: A + B, 34: lambda: A - B, 35: lambda: A - B, 36: lambda: A & B, 37: lambda: A | B, 38: lambda: A ^ B, 39: lambda: ~(A | B), 42: lambda: sg(A) < sg(B), 43: lambda: A < B}[fn]() & 0xFFFFFFFF
            elif op == 1:
                if (sg(A) >= 0) == (rt & 1): t = br; R[31] = nx if rt & 16 else R[31]; nx = t
            elif op in (2, 3):
                if op == 3: R[31] = nx
                nx = pc & 0xF0000000 | (i & 0x3FFFFFF) << 2
            elif op == 4: nx = br if A == B else nx
            elif op == 5: nx = br if A != B else nx
            elif op == 6: nx = br if sg(A) <= 0 else nx
            elif op == 7: nx = br if sg(A) > 0 else nx
            elif op < 16: R[rt] = [A + im, A + im, sg(A) < im, A < (im & 0xFFFFFFFF), A & i & 0xFFFF, A | i & 0xFFFF, A ^ i & 0xFFFF, (i & 0xFFFF) << 16][op - 8] & 0xFFFFFFFF
            elif op == 0x12:
                if rs & 16: s.l.t_op(i)
                elif rs == 0: R[rt] = s.l.t_mfc(rd)
                elif rs == 2: R[rt] = s.l.t_cfc(rd)
                elif rs == 4: s.l.t_mtc(rd, B)
                elif rs == 6: s.l.t_ctc(rd, B)
            elif op == 0x32: s.l.t_mtc(rt, s.r('I', A + im & 0xFFFFFFFF))
            elif op == 0x3A: s.w('I', A + im & 0xFFFFFFFF, s.l.t_mfc(rt))
            elif op in (0x28, 0x29, 0x2B): s.w({0x28: 'B', 0x29: 'H', 0x2B: 'I'}[op], A + im & 0xFFFFFFFF, B)
            elif op in (0x20, 0x21, 0x23, 0x24, 0x25): R[rt] = s.r({0x20: 'b', 0x21: 'h', 0x23: 'I', 0x24: 'B', 0x25: 'H'}[op], A + im & 0xFFFFFFFF) & 0xFFFFFFFF
            elif op in (0x22, 0x26):
                a = A + im & 0xFFFFFFFF; w = s.r('I', a & ~3); k = a & 3
                R[rt] = (B & (0xFFFFFF >> k * 8) | w << (24 - k * 8) & 0xFFFFFFFF) if op == 0x22 else (B & ~(0xFFFFFFFF >> k * 8) & 0xFFFFFFFF | w >> k * 8)
            elif op in (0x2A, 0x2E):
                a = A + im & 0xFFFFFFFF; w = s.r('I', a & ~3); k = a & 3
                s.w('I', a & ~3, (w & ~(0xFFFFFFFF >> (24 - k * 8)) | B >> (24 - k * 8)) if op == 0x2A else (w & ((1 << k * 8) - 1) | B << k * 8))
            else: raise RuntimeError('instrucao %08x em %08x' % (i, pc - 4))
            R[0] = 0
        return sg(R[2])

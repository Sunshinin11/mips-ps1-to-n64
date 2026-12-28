/* chama as funcoes da libgte com entradas ao acaso e resume o que elas devolvem, campo por campo (o mesmo numero no computador e no N64) */
static uint32_t H_; static void soma(long v) { H_ = (H_ ^ (uint32_t)v) * 0x01000193; }
static int meio(int n) { return (int)(sorte() % (2 * n + 1)) - n; }
static void sv(SVECTOR *v, int n) { v->vx = meio(n); v->vy = meio(n); v->vz = meio(n); v->pad = 0; }
static void lv(VECTOR *v, int n) { v->vx = meio(n); v->vy = meio(n); v->vz = meio(n); v->pad = 0; }
static void mt(MATRIX *m) { for (int i = 0; i < 9; i++) m->m[i / 3][i % 3] = meio(4096); for (int i = 0; i < 3; i++) m->t[i] = meio(3000); }
static void cv(CVECTOR *c) { uint32_t v = sorte(); c->r = v; c->g = v >> 8; c->b = v >> 16; c->cd = v >> 24; }
static void rs(const SVECTOR *v) { soma(v->vx); soma(v->vy); soma(v->vz); }
static void rl(const VECTOR *v) { soma(v->vx); soma(v->vy); soma(v->vz); }
static void rm(const MATRIX *m) { for (int i = 0; i < 9; i++) soma(m->m[i / 3][i % 3]); for (int i = 0; i < 3; i++) soma(m->t[i]); }
static void rc(const CVECTOR *c) { soma(c->r | c->g << 8 | c->b << 16); soma(c->cd); }
static void rp(const DVECTOR *s, int n) { for (int i = 0; i < n; i++) { soma(s[i].vx); soma(s[i].vy); } }
#define S_(i) ((long *)&s[i])
static uint32_t libgte(void) {
    static MATRIX a, b, o; static SVECTOR v[4], n[3], u; static VECTOR p, q, r; static CVECTOR k, w[3]; static DVECTOR s[4]; long d = 0, z = 0, f = 0, e = 0; H_ = 0x811C9DC5; g_sorte = 0xABCDEF; memset(&o, 0, sizeof o); memset(&gte64, 0, sizeof gte64);
    for (int t = 0; t < 500; t++) {
        InitGeom(); long i1 = meio(200), i2 = meio(200); SetGeomOffset(i1, i2); SetGeomScreen(200 + sorte() % 400); mt(&a); mt(&b); for (int i = 0; i < 4; i++) sv(&v[i], 1500); for (int i = 0; i < 3; i++) sv(&n[i], 4096); lv(&p, 100000); lv(&q, 4000); cv(&k); SetFogNear(sorte() % 3000 + 1, 320);
        soma(rsin(meio(9000))); soma(rcos(meio(9000))); i1 = meio(90000); i2 = meio(3000); soma(ratan2(i1, i2)); soma(SquareRoot0(sorte() >> 5)); soma(SquareRoot12(sorte() >> 9)); InvSquareRoot(sorte() >> 7, &d, &z); soma(d); soma(z);
        soma(VectorNormal(&q, &r)); rl(&r); soma(VectorNormalS(&q, &u)); rs(&u); Square0(&q, &r); rl(&r); OuterProduct12(&q, &p, &r); rl(&r);
        RotMatrix(&v[0], &o); rm(&o); RotMatrixYXZ(&v[1], &o); rm(&o); RotMatrixX(meio(5000), &o); RotMatrixY(meio(5000), &o); RotMatrixZ(meio(5000), &o); TransMatrix(&o, &q); ScaleMatrix(&o, &q); rm(&o); ScaleMatrixL(&o, &q); rm(&o); TransposeMatrix(&a, &o); rm(&o);
        MulMatrix0(&a, &b, &o); rm(&o); CompMatrix(&a, &b, &o); rm(&o); ApplyMatrixLV(&a, &p, &r); rl(&r); ApplyMatrix(&a, &v[2], &r); rl(&r); ApplyMatrixSV(&a, &v[2], &u); rs(&u); SetMulMatrix(&a, &b); ApplyRotMatrix(&v[0], &r); rl(&r); MulRotMatrix0(&b, &o); rm(&o);
        SetRotMatrix(&a); SetTransMatrix(&a); SetLightMatrix(&b); SetColorMatrix(&a); SetBackColor(sorte() & 255, 20, 30); SetFarColor(200, sorte() & 255, 60); PushMatrix(); SetRotMatrix(&b); PopMatrix(); ReadRotMatrix(&o); rm(&o); ReadLightMatrix(&o); rm(&o);
        RotTrans(&v[0], &r, &f); rl(&r); soma(f); soma(RotTransPers(&v[0], S_(0), &d, &f)); soma(d); soma(f); soma(RotTransPers3(&v[0], &v[1], &v[2], S_(0), S_(1), S_(2), &d, &f)); soma(d); soma(f); soma(RotAverage4(&v[0], &v[1], &v[2], &v[3], S_(0), S_(1), S_(2), S_(3), &d, &f)); rp(s, 4); soma(f);
        soma(NormalClip(gte64_p(&s[0]), gte64_p(&s[1]), gte64_p(&s[2]))); soma(RotAverageNclip4(&v[3], &v[1], &v[2], &v[0], S_(0), S_(1), S_(2), S_(3), &d, &e, &f)); rp(s, 4); soma(e); soma(f); soma(RotAverageNclipColorCol3(&v[2], &v[1], &v[0], &n[0], &n[1], &n[2], &k, S_(0), S_(1), S_(2), &w[0], &w[1], &w[2], &e, &f)); rp(s, 3); for (int i = 0; i < 3; i++) rc(&w[i]);
        LocalLight(&n[0], &r); rl(&r); NormalColor(&n[1], &w[0]); rc(&w[0]); NormalColorCol(&n[2], &k, &w[0]); rc(&w[0]); NormalColorDpq(&n[0], &k, sorte() % 4097, &w[0]); rc(&w[0]); NormalColorDpq3(&n[0], &n[1], &n[2], &k, sorte() % 4097, &w[0], &w[1], &w[2]); for (int i = 0; i < 3; i++) rc(&w[i]);
        DpqColor(&k, sorte() % 4097, &w[0]); rc(&w[0]); DpqColor3(&k, &w[1], &w[2], sorte() % 4097, &w[0], &w[1], &w[2]); for (int i = 0; i < 3; i++) rc(&w[i]); ColorCol(&q, &k, &w[0]); rc(&w[0]); ColorDpq(&q, &k, sorte() % 4097, &w[0]); rc(&w[0]); Intpl(&n[1], sorte() % 4097, &w[0]); rc(&w[0]); SetFogNearFar(500, 5000, 320); soma(gte64_cfc(27)); soma(gte64_cfc(28));
    }
    return H_;
}

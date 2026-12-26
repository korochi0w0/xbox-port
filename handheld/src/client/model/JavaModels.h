// Java 1.12.2's own model classes, turned into C++ by a script. See JavaModelKit.h for the names.
#ifndef NET_MINECRAFT_CLIENT_MODEL__JavaModels_H__
#define NET_MINECRAFT_CLIENT_MODEL__JavaModels_H__
#include "JavaModelKit.h"

class bpx: public bqf
{ // Biped
public:
    using bqf::m_a; using bqf::m_b;
    int l, m;
    int pose; // 0 at the sides, 1 a zombie's, 2 drawing a bow, 3 something held
    void arms(float f4) {
        if (pose == 1) {
            const float f = rk::m_a(o * 3.14159265f), f2 = rk::m_a((1 - (1 - o) * (1 - o)) * 3.14159265f);
            h->h = i->h = 0;
            h->g = -(0.1f - f * 0.6f); i->g = 0.1f - f * 0.6f;
            h->f = i->f = -3.14159265f / 2.25f + f * 1.2f - f2 * 0.4f;
            h->h += rk::m_b(f4 * 0.09f) * 0.05f + 0.05f; i->h -= rk::m_b(f4 * 0.09f) * 0.05f + 0.05f;
            h->f += rk::m_a(f4 * 0.067f) * 0.05f; i->f -= rk::m_a(f4 * 0.067f) * 0.05f;
        } else if (pose == 2) {
            h->g = -0.1f + e->g; i->g = 0.1f + e->g + 0.4f;
            h->f = i->f = -1.5707964f + e->f;
        } else if (pose == 3 && o <= 0) h->f = h->f * 0.5f - 0.31415927f;
    }

    brs* e;
    brs* f;
    brs* g;
    brs* h;
    brs* i;
    brs* j;
    brs* k;
    bool n;

    bpx(): bpx(0.0f) {
    }

    bpx(float f2): bpx(f2, 0.0f, 64, 32) {
    }

    bpx(float f2, float f3, int n2, int n3) {
        this->l = 0;
        this->m = 0; this->n = false; this->pose = 0;
        this->s = n2;
        this->t = n3;
        this->e = new brs(this, 0, 0);
        this->e->m_a(-4.0f, -8.0f, -4.0f, 8, 8, 8, f2);
        this->e->m_a(0.0f, 0.0f + f3, 0.0f);
        this->f = new brs(this, 32, 0);
        this->f->m_a(-4.0f, -8.0f, -4.0f, 8, 8, 8, f2 + 0.5f);
        this->f->m_a(0.0f, 0.0f + f3, 0.0f);
        this->g = new brs(this, 16, 16);
        this->g->m_a(-4.0f, 0.0f, -2.0f, 8, 12, 4, f2);
        this->g->m_a(0.0f, 0.0f + f3, 0.0f);
        this->h = new brs(this, 40, 16);
        this->h->m_a(-3.0f, -2.0f, -2.0f, 4, 12, 4, f2);
        this->h->m_a(-5.0f, 2.0f + f3, 0.0f);
        this->i = new brs(this, 40, 16);
        this->i->i = true;
        this->i->m_a(-1.0f, -2.0f, -2.0f, 4, 12, 4, f2);
        this->i->m_a(5.0f, 2.0f + f3, 0.0f);
        this->j = new brs(this, 0, 16);
        this->j->m_a(-2.0f, 0.0f, -2.0f, 4, 12, 4, f2);
        this->j->m_a(-1.9f, 12.0f + f3, 0.0f);
        this->k = new brs(this, 0, 16);
        this->k->i = true;
        this->k->m_a(-2.0f, 0.0f, -2.0f, 4, 12, 4, f2);
        this->k->m_a(1.9f, 12.0f + f3, 0.0f);
    }

    void m_a(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        this->m_a(f2, f3, f4, f5, f6, f7, vg2);
        bus::m_G();
        if (this->q) {
            float f8 = 2.0f;
            bus::m_b(0.75f, 0.75f, 0.75f);
            bus::m_c(0.0f, 16.0f * f7, 0.0f);
            this->e->m_a(f7);
            bus::m_H();
            bus::m_G();
            bus::m_b(0.5f, 0.5f, 0.5f);
            bus::m_c(0.0f, 24.0f * f7, 0.0f);
            this->g->m_a(f7);
            this->h->m_a(f7);
            this->i->m_a(f7);
            this->j->m_a(f7);
            this->k->m_a(f7);
            this->f->m_a(f7);
        } else {
            if (this->n) {
                bus::m_c(0.0f, 0.2f, 0.0f);
            }
            this->e->m_a(f7);
            this->g->m_a(f7);
            this->h->m_a(f7);
            this->i->m_a(f7);
            this->j->m_a(f7);
            this->k->m_a(f7);
            this->f->m_a(f7);
        }
        bus::m_H();
    }

    void m_a(float f2, float f3, float f4, float f5, float f6, float f7, Entity* vg2) {
        bool bl2 = false;
        this->e->g = f5 * (3.14159265f / 180);
        this->e->f = bl2 ? -0.7853982f : f6 * (3.14159265f / 180);
        this->g->g = 0.0f;
        this->h->e = 0.0f;
        this->h->c = -5.0f;
        this->i->e = 0.0f;
        this->i->c = 5.0f;
        float f8 = 1.0f;
        if (f8 < 1.0f) {
            f8 = 1.0f;
        }
        this->h->f = rk::m_b(f2 * 0.6662f + 3.14159265f) * 2.0f * f3 * 0.5f / f8;
        this->i->f = rk::m_b(f2 * 0.6662f) * 2.0f * f3 * 0.5f / f8;
        this->h->h = 0.0f;
        this->i->h = 0.0f;
        this->j->f = rk::m_b(f2 * 0.6662f) * 1.4f * f3 / f8;
        this->k->f = rk::m_b(f2 * 0.6662f + 3.14159265f) * 1.4f * f3 / f8;
        this->j->g = 0.0f;
        this->k->g = 0.0f;
        this->j->h = 0.0f;
        this->k->h = 0.0f;
        if (this->p) {
            this->h->f += -0.62831855f;
            this->i->f += -0.62831855f;
            this->j->f = -1.4137167f;
            this->j->g = 0.31415927f;
            this->j->h = 0.07853982f;
            this->k->f = -1.4137167f;
            this->k->g = -0.31415927f;
            this->k->h = -0.07853982f;
        }
        this->h->g = 0.0f;
        this->h->h = 0.0f;
        if (this->o > 0.0f) {
            brs* brs2 = this->h;
            float f9 = this->o;
            this->g->g = rk::m_a(rk::m_c(f9) * (3.14159265f * 2)) * 0.2f;
            this->h->e = rk::m_a(this->g->g) * 5.0f;
            this->h->c = -rk::m_b(this->g->g) * 5.0f;
            this->i->e = -rk::m_a(this->g->g) * 5.0f;
            this->i->c = rk::m_b(this->g->g) * 5.0f;
            this->h->g += this->g->g;
            this->i->g += this->g->g;
            this->i->f += this->g->g;
            f9 = 1.0f - this->o;
            f9 *= f9;
            f9 *= f9;
            f9 = 1.0f - f9;
            float f10 = rk::m_a(f9 * 3.14159265f);
            float f11 = rk::m_a(this->o * 3.14159265f) * -(this->e->f - 0.7f) * 0.75f;
            brs2->f = (float)((double)brs2->f - ((double)f10 * 1.2 + (double)f11));
            brs2->g += this->g->g * 2.0f;
            brs2->h += rk::m_a(this->o * 3.14159265f) * -0.4f;
        }
        if (this->n) {
            this->g->f = 0.5f;
            this->h->f += 0.4f;
            this->i->f += 0.4f;
            this->j->e = 4.0f;
            this->k->e = 4.0f;
            this->j->d = 9.0f;
            this->k->d = 9.0f;
            this->e->d = 1.0f;
        } else {
            this->g->f = 0.0f;
            this->j->e = 0.1f;
            this->k->e = 0.1f;
            this->j->d = 12.0f;
            this->k->d = 12.0f;
            this->e->d = 0.0f;
        }
        this->h->h += rk::m_b(f4 * 0.09f) * 0.05f + 0.05f;
        this->i->h -= rk::m_b(f4 * 0.09f) * 0.05f + 0.05f;
        this->h->f += rk::m_a(f4 * 0.067f) * 0.05f;
        this->i->f -= rk::m_a(f4 * 0.067f) * 0.05f;
        arms(f4);
        bqf::m_a(this->e, this->f);
    }

    void m_a(bool bl2) {
        this->e->j = bl2;
        this->f->j = bl2;
        this->g->j = bl2;
        this->h->j = bl2;
        this->i->j = bl2;
        this->j->j = bl2;
        this->k->j = bl2;
    }

};

class bqm: public bqf
{ // Quadruped
public:
    using bqf::m_a; using bqf::m_b;

    brs* a;
    brs* b;
    brs* c;
    brs* d;
    brs* e;
    brs* f;
    float g;
    float h;

    bqm(int n2, float f2) {
        this->a = new brs(this, 0, 0);
        this->g = 8.0f;
        this->h = 4.0f;
        this->a->m_a(-4.0f, -4.0f, -8.0f, 8, 8, 8, f2);
        this->a->m_a(0.0f, 18 - n2, -6.0f);
        this->b = new brs(this, 28, 8);
        this->b->m_a(-5.0f, -10.0f, -7.0f, 10, 16, 8, f2);
        this->b->m_a(0.0f, 17 - n2, 2.0f);
        this->c = new brs(this, 0, 16);
        this->c->m_a(-2.0f, 0.0f, -2.0f, 4, n2, 4, f2);
        this->c->m_a(-3.0f, 24 - n2, 7.0f);
        this->d = new brs(this, 0, 16);
        this->d->m_a(-2.0f, 0.0f, -2.0f, 4, n2, 4, f2);
        this->d->m_a(3.0f, 24 - n2, 7.0f);
        this->e = new brs(this, 0, 16);
        this->e->m_a(-2.0f, 0.0f, -2.0f, 4, n2, 4, f2);
        this->e->m_a(-3.0f, 24 - n2, -5.0f);
        this->f = new brs(this, 0, 16);
        this->f->m_a(-2.0f, 0.0f, -2.0f, 4, n2, 4, f2);
        this->f->m_a(3.0f, 24 - n2, -5.0f);
    }

    void m_a(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        this->m_a(f2, f3, f4, f5, f6, f7, vg2);
        if (this->q) {
            float f8 = 2.0f;
            bus::m_G();
            bus::m_c(0.0f, this->g * f7, this->h * f7);
            this->a->m_a(f7);
            bus::m_H();
            bus::m_G();
            bus::m_b(0.5f, 0.5f, 0.5f);
            bus::m_c(0.0f, 24.0f * f7, 0.0f);
            this->b->m_a(f7);
            this->c->m_a(f7);
            this->d->m_a(f7);
            this->e->m_a(f7);
            this->f->m_a(f7);
            bus::m_H();
        } else {
            this->a->m_a(f7);
            this->b->m_a(f7);
            this->c->m_a(f7);
            this->d->m_a(f7);
            this->e->m_a(f7);
            this->f->m_a(f7);
        }
    }

    void m_a(float f2, float f3, float f4, float f5, float f6, float f7, Entity* vg2) {
        this->a->f = f6 * (3.14159265f / 180);
        this->a->g = f5 * (3.14159265f / 180);
        this->b->f = 1.5707964f;
        this->c->f = rk::m_b(f2 * 0.6662f) * 1.4f * f3;
        this->d->f = rk::m_b(f2 * 0.6662f + 3.14159265f) * 1.4f * f3;
        this->e->f = rk::m_b(f2 * 0.6662f + 3.14159265f) * 1.4f * f3;
        this->f->f = rk::m_b(f2 * 0.6662f) * 1.4f * f3;
    }

};

class brkWolf: public bqf
{ // Wolf
public:
    using bqf::m_a; using bqf::m_b;

    brs* a;
    brs* b;
    brs* c;
    brs* d;
    brs* e;
    brs* f;
    brs* g;
    brs* h;

    brkWolf() {
        float f2 = 0.0f;
        float f3 = 13.5f;
        this->a = new brs(this, 0, 0);
        this->a->m_a(-2.0f, -3.0f, -2.0f, 6, 6, 4, 0.0f);
        this->a->m_a(-1.0f, 13.5f, -7.0f);
        this->b = new brs(this, 18, 14);
        this->b->m_a(-3.0f, -2.0f, -3.0f, 6, 9, 6, 0.0f);
        this->b->m_a(0.0f, 14.0f, 2.0f);
        this->h = new brs(this, 21, 0);
        this->h->m_a(-3.0f, -3.0f, -3.0f, 8, 6, 7, 0.0f);
        this->h->m_a(-1.0f, 14.0f, 2.0f);
        this->c = new brs(this, 0, 18);
        this->c->m_a(0.0f, 0.0f, -1.0f, 2, 8, 2, 0.0f);
        this->c->m_a(-2.5f, 16.0f, 7.0f);
        this->d = new brs(this, 0, 18);
        this->d->m_a(0.0f, 0.0f, -1.0f, 2, 8, 2, 0.0f);
        this->d->m_a(0.5f, 16.0f, 7.0f);
        this->e = new brs(this, 0, 18);
        this->e->m_a(0.0f, 0.0f, -1.0f, 2, 8, 2, 0.0f);
        this->e->m_a(-2.5f, 16.0f, -4.0f);
        this->f = new brs(this, 0, 18);
        this->f->m_a(0.0f, 0.0f, -1.0f, 2, 8, 2, 0.0f);
        this->f->m_a(0.5f, 16.0f, -4.0f);
        this->g = new brs(this, 9, 18);
        this->g->m_a(0.0f, 0.0f, -1.0f, 2, 8, 2, 0.0f);
        this->g->m_a(-1.0f, 12.0f, 8.0f);
        this->a->m_a(16, 14)->m_a(-2.0f, -5.0f, 0.0f, 2, 2, 1, 0.0f);
        this->a->m_a(16, 14)->m_a(2.0f, -5.0f, 0.0f, 2, 2, 1, 0.0f);
        this->a->m_a(0, 10)->m_a(-0.5f, 0.0f, -5.0f, 3, 3, 4, 0.0f);
    }

    void m_a(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        bqf::m_a(vg2, f2, f3, f4, f5, f6, f7);
        this->m_a(f2, f3, f4, f5, f6, f7, vg2);
        if (this->q) {
            float f8 = 2.0f;
            bus::m_G();
            bus::m_c(0.0f, 5.0f * f7, 2.0f * f7);
            this->a->m_b(f7);
            bus::m_H();
            bus::m_G();
            bus::m_b(0.5f, 0.5f, 0.5f);
            bus::m_c(0.0f, 24.0f * f7, 0.0f);
            this->b->m_a(f7);
            this->c->m_a(f7);
            this->d->m_a(f7);
            this->e->m_a(f7);
            this->f->m_a(f7);
            this->g->m_b(f7);
            this->h->m_a(f7);
            bus::m_H();
        } else {
            this->a->m_b(f7);
            this->b->m_a(f7);
            this->c->m_a(f7);
            this->d->m_a(f7);
            this->e->m_a(f7);
            this->f->m_a(f7);
            this->g->m_b(f7);
            this->h->m_a(f7);
        }
    }

    void m_a(JavaMob* vp2, float f2, float f3, float f4) {
        JavaMob* aam2 = ((JavaMob*)vp2);
        this->g->g = aam2->angry() ? 0.0f : rk::m_b(f2 * 0.6662f) * 1.4f * f3;
        if (aam2->sitting()) {
            this->h->m_a(-1.0f, 16.0f, -3.0f);
            this->h->f = 1.2566371f;
            this->h->g = 0.0f;
            this->b->m_a(0.0f, 18.0f, 0.0f);
            this->b->f = 0.7853982f;
            this->g->m_a(-1.0f, 21.0f, 6.0f);
            this->c->m_a(-2.5f, 22.0f, 2.0f);
            this->c->f = 4.712389f;
            this->d->m_a(0.5f, 22.0f, 2.0f);
            this->d->f = 4.712389f;
            this->e->f = 5.811947f;
            this->e->m_a(-2.49f, 17.0f, -4.0f);
            this->f->f = 5.811947f;
            this->f->m_a(0.51f, 17.0f, -4.0f);
        } else {
            this->b->m_a(0.0f, 14.0f, 2.0f);
            this->b->f = 1.5707964f;
            this->h->m_a(-1.0f, 14.0f, -3.0f);
            this->h->f = this->b->f;
            this->g->m_a(-1.0f, 12.0f, 8.0f);
            this->c->m_a(-2.5f, 16.0f, 7.0f);
            this->d->m_a(0.5f, 16.0f, 7.0f);
            this->e->m_a(-2.5f, 16.0f, -4.0f);
            this->f->m_a(0.5f, 16.0f, -4.0f);
            this->c->f = rk::m_b(f2 * 0.6662f) * 1.4f * f3;
            this->d->f = rk::m_b(f2 * 0.6662f + 3.14159265f) * 1.4f * f3;
            this->e->f = rk::m_b(f2 * 0.6662f + 3.14159265f) * 1.4f * f3;
            this->f->f = rk::m_b(f2 * 0.6662f) * 1.4f * f3;
        }
        this->a->h = aam2->begging(f4);
        this->h->h = 0;
        this->b->h = 0;
        this->g->h = 0;
    }

    void m_a(float f2, float f3, float f4, float f5, float f6, float f7, Entity* vg2) {
        bqf::m_a(f2, f3, f4, f5, f6, f7, vg2);
        this->a->f = f6 * (3.14159265f / 180);
        this->a->g = f5 * (3.14159265f / 180);
        this->g->f = f4;
    }

};

class bqg: public bqf
{ // Ocelot
public:
    using bqf::m_a; using bqf::m_b;

    brs* a;
    brs* b;
    brs* c;
    brs* d;
    brs* e;
    brs* f;
    brs* g;
    brs* h;
    int i;

    bqg() {
        this->i = 1;
        this->m_a("head.main", 0, 0);
        this->m_a("head.nose", 0, 24);
        this->m_a("head.ear1", 0, 10);
        this->m_a("head.ear2", 6, 10);
        this->g = new brs(this, "head");
        this->g->m_a("main", -2.5f, -2.0f, -3.0f, 5, 4, 5);
        this->g->m_a("nose", -1.5f, 0.0f, -4.0f, 3, 2, 2);
        this->g->m_a("ear1", -2.0f, -3.0f, 0.0f, 1, 1, 2);
        this->g->m_a("ear2", 1.0f, -3.0f, 0.0f, 1, 1, 2);
        this->g->m_a(0.0f, 15.0f, -9.0f);
        this->h = new brs(this, 20, 0);
        this->h->m_a(-2.0f, 3.0f, -8.0f, 4, 16, 6, 0.0f);
        this->h->m_a(0.0f, 12.0f, -10.0f);
        this->e = new brs(this, 0, 15);
        this->e->m_a(-0.5f, 0.0f, 0.0f, 1, 8, 1);
        this->e->f = 0.9f;
        this->e->m_a(0.0f, 15.0f, 8.0f);
        this->f = new brs(this, 4, 15);
        this->f->m_a(-0.5f, 0.0f, 0.0f, 1, 8, 1);
        this->f->m_a(0.0f, 20.0f, 14.0f);
        this->a = new brs(this, 8, 13);
        this->a->m_a(-1.0f, 0.0f, 1.0f, 2, 6, 2);
        this->a->m_a(1.1f, 18.0f, 5.0f);
        this->b = new brs(this, 8, 13);
        this->b->m_a(-1.0f, 0.0f, 1.0f, 2, 6, 2);
        this->b->m_a(-1.1f, 18.0f, 5.0f);
        this->c = new brs(this, 40, 0);
        this->c->m_a(-1.0f, 0.0f, 0.0f, 2, 10, 2);
        this->c->m_a(1.2f, 13.8f, -5.0f);
        this->d = new brs(this, 40, 0);
        this->d->m_a(-1.0f, 0.0f, 0.0f, 2, 10, 2);
        this->d->m_a(-1.2f, 13.8f, -5.0f);
    }

    void m_a(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        this->m_a(f2, f3, f4, f5, f6, f7, vg2);
        if (this->q) {
            float f8 = 2.0f;
            bus::m_G();
            bus::m_b(0.75f, 0.75f, 0.75f);
            bus::m_c(0.0f, 10.0f * f7, 4.0f * f7);
            this->g->m_a(f7);
            bus::m_H();
            bus::m_G();
            bus::m_b(0.5f, 0.5f, 0.5f);
            bus::m_c(0.0f, 24.0f * f7, 0.0f);
            this->h->m_a(f7);
            this->a->m_a(f7);
            this->b->m_a(f7);
            this->c->m_a(f7);
            this->d->m_a(f7);
            this->e->m_a(f7);
            this->f->m_a(f7);
            bus::m_H();
        } else {
            this->g->m_a(f7);
            this->h->m_a(f7);
            this->e->m_a(f7);
            this->f->m_a(f7);
            this->a->m_a(f7);
            this->b->m_a(f7);
            this->c->m_a(f7);
            this->d->m_a(f7);
        }
    }

    void m_a(float f2, float f3, float f4, float f5, float f6, float f7, Entity* vg2) {
        this->g->f = f6 * (3.14159265f / 180);
        this->g->g = f5 * (3.14159265f / 180);
        if (this->i != 3) {
            this->h->f = 1.5707964f;
            if (this->i == 2) {
                this->a->f = rk::m_b(f2 * 0.6662f) * f3;
                this->b->f = rk::m_b(f2 * 0.6662f + 0.3f) * f3;
                this->c->f = rk::m_b(f2 * 0.6662f + 3.14159265f + 0.3f) * f3;
                this->d->f = rk::m_b(f2 * 0.6662f + 3.14159265f) * f3;
                this->f->f = 1.7278761f + 0.31415927f * rk::m_b(f2) * f3;
            } else {
                this->a->f = rk::m_b(f2 * 0.6662f) * f3;
                this->b->f = rk::m_b(f2 * 0.6662f + 3.14159265f) * f3;
                this->c->f = rk::m_b(f2 * 0.6662f + 3.14159265f) * f3;
                this->d->f = rk::m_b(f2 * 0.6662f) * f3;
                this->f->f = this->i == 1 ? 1.7278761f + 0.7853982f * rk::m_b(f2) * f3 : 1.7278761f + 0.47123894f * rk::m_b(f2) * f3;
            }
        }
    }

    void m_a(JavaMob* vp2, float f2, float f3, float f4) {
        JavaMob* aab2 = ((JavaMob*)vp2);
        this->h->d = 12.0f;
        this->h->e = -10.0f;
        this->g->d = 15.0f;
        this->g->e = -9.0f;
        this->e->d = 15.0f;
        this->e->e = 8.0f;
        this->f->d = 20.0f;
        this->f->e = 14.0f;
        this->c->d = 13.8f;
        this->c->e = -5.0f;
        this->d->d = 13.8f;
        this->d->e = -5.0f;
        this->a->d = 18.0f;
        this->a->e = 5.0f;
        this->b->d = 18.0f;
        this->b->e = 5.0f;
        this->e->f = 0.9f;
        if (aab2->isSneaking()) {
            this->h->d += 1.0f;
            this->g->d += 2.0f;
            this->e->d += 1.0f;
            this->f->d += -4.0f;
            this->f->e += 2.0f;
            this->e->f = 1.5707964f;
            this->f->f = 1.5707964f;
            this->i = 0;
        } else if (aab2->angry()) {
            this->f->d = this->e->d;
            this->f->e += 2.0f;
            this->e->f = 1.5707964f;
            this->f->f = 1.5707964f;
            this->i = 2;
        } else if (aab2->sitting()) {
            this->h->f = 0.7853982f;
            this->h->d += -4.0f;
            this->h->e += 5.0f;
            this->g->d += -3.3f;
            this->g->e += 1.0f;
            this->e->d += 8.0f;
            this->e->e += -2.0f;
            this->f->d += 2.0f;
            this->f->e += -0.8f;
            this->e->f = 1.7278761f;
            this->f->f = 2.670354f;
            this->c->f = -0.15707964f;
            this->c->d = 15.8f;
            this->c->e = -7.0f;
            this->d->f = -0.15707964f;
            this->d->d = 15.8f;
            this->d->e = -7.0f;
            this->a->f = -1.5707964f;
            this->a->d = 21.0f;
            this->a->e = 1.0f;
            this->b->f = -1.5707964f;
            this->b->d = 21.0f;
            this->b->e = 1.0f;
            this->i = 3;
        } else {
            this->i = 1;
        }
    }

};

class brb: public bqf
{ // Squid
public:
    using bqf::m_a; using bqf::m_b;

    brs* a;
    brs* b[8] = {};

    brb() {
        int n2 = -16;
        this->a = new brs(this, 0, 0);
        this->a->m_a(-6.0f, -8.0f, -6.0f, 12, 16, 12);
        this->a->d += 8.0f;
        for (int i2 = 0; i2 < 8; ++i2) {
            this->b[i2] = new brs(this, 48, 0);
            double d2 = (double)i2 * 3.14159265 * 2.0 / (double)8;
            float f2 = (float)cosf(d2) * 5.0f;
            float f3 = (float)sinf(d2) * 5.0f;
            this->b[i2]->m_a(-1.0f, 0.0f, -1.0f, 2, 18, 2);
            this->b[i2]->c = f2;
            this->b[i2]->e = f3;
            this->b[i2]->d = 15.0f;
            d2 = (double)i2 * 3.14159265 * -2.0 / (double)8 + 1.5707963267948966;
            this->b[i2]->g = (float)d2;
        }
    }

    void m_a(float f2, float f3, float f4, float f5, float f6, float f7, Entity* vg2) {
        for (int bi = 0; bi < (int)(sizeof(this->b) / sizeof(this->b[0])) && this->b[bi]; ++bi) { brs* brs2 = this->b[bi];
            brs2->f = f4;
        }
    }

    void m_a(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        this->m_a(f2, f3, f4, f5, f6, f7, vg2);
        this->a->m_a(f7);
        for (int bi = 0; bi < (int)(sizeof(this->b) / sizeof(this->b[0])) && this->b[bi]; ++bi) { brs* brs2 = this->b[bi];
            brs2->m_a(f7);
        }
    }

};

class bpg: public bqf
{ // Bat
public:
    using bqf::m_a; using bqf::m_b;

    brs* a;
    brs* b;
    brs* c;
    brs* d;
    brs* e;
    brs* f;

    bpg() {
        this->s = 64;
        this->t = 64;
        this->a = new brs(this, 0, 0);
        this->a->m_a(-3.0f, -3.0f, -3.0f, 6, 6, 6);
        brs* brs2 = new brs(this, 24, 0);
        brs2->m_a(-4.0f, -6.0f, -2.0f, 3, 4, 1);
        this->a->m_a(brs2);
        brs* brs3 = new brs(this, 24, 0);
        brs3->i = true;
        brs3->m_a(1.0f, -6.0f, -2.0f, 3, 4, 1);
        this->a->m_a(brs3);
        this->b = new brs(this, 0, 16);
        this->b->m_a(-3.0f, 4.0f, -3.0f, 6, 12, 6);
        this->b->m_a(0, 34)->m_a(-5.0f, 16.0f, 0.0f, 10, 6, 1);
        this->c = new brs(this, 42, 0);
        this->c->m_a(-12.0f, 1.0f, 1.5f, 10, 16, 1);
        this->e = new brs(this, 24, 16);
        this->e->m_a(-12.0f, 1.0f, 1.5f);
        this->e->m_a(-8.0f, 1.0f, 0.0f, 8, 12, 1);
        this->d = new brs(this, 42, 0);
        this->d->i = true;
        this->d->m_a(2.0f, 1.0f, 1.5f, 10, 16, 1);
        this->f = new brs(this, 24, 16);
        this->f->i = true;
        this->f->m_a(12.0f, 1.0f, 1.5f);
        this->f->m_a(0.0f, 1.0f, 0.0f, 8, 12, 1);
        this->b->m_a(this->c);
        this->b->m_a(this->d);
        this->c->m_a(this->e);
        this->d->m_a(this->f);
    }

    void m_a(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        this->m_a(f2, f3, f4, f5, f6, f7, vg2);
        this->a->m_a(f7);
        this->b->m_a(f7);
    }

    void m_a(float f2, float f3, float f4, float f5, float f6, float f7, Entity* vg2) {
        if ((((JavaMob*)vg2))->resting()) {
            this->a->f = f6 * (3.14159265f / 180);
            this->a->g = 3.14159265f - f5 * (3.14159265f / 180);
            this->a->h = 3.14159265f;
            this->a->m_a(0.0f, -2.0f, 0.0f);
            this->c->m_a(-3.0f, 0.0f, 3.0f);
            this->d->m_a(3.0f, 0.0f, 3.0f);
            this->b->f = 3.14159265f;
            this->c->f = -0.15707964f;
            this->c->g = -1.2566371f;
            this->e->g = -1.7278761f;
            this->d->f = this->c->f;
            this->d->g = -this->c->g;
            this->f->g = -this->e->g;
        } else {
            this->a->f = f6 * (3.14159265f / 180);
            this->a->g = f5 * (3.14159265f / 180);
            this->a->h = 0.0f;
            this->a->m_a(0.0f, 0.0f, 0.0f);
            this->c->m_a(0.0f, 0.0f, 0.0f);
            this->d->m_a(0.0f, 0.0f, 0.0f);
            this->b->f = 0.7853982f + rk::m_b(f4 * 0.1f) * 0.15f;
            this->b->g = 0.0f;
            this->c->g = rk::m_b(f4 * 1.3f) * 3.14159265f * 0.25f;
            this->d->g = -this->c->g;
            this->e->g = this->c->g * 0.5f;
            this->f->g = -this->c->g * 0.5f;
        }
    }

};

class bqn: public bqf
{ // Rabbit
public:
    using bqf::m_a; using bqf::m_b;

    brs* a;
    brs* b;
    brs* c;
    brs* d;
    brs* e;
    brs* f;
    brs* g;
    brs* h;
    brs* i;
    brs* j;
    brs* k;
    brs* l;
    float m;

    bqn() {
        this->m_a("head.main", 0, 0);
        this->m_a("head.nose", 0, 24);
        this->m_a("head.ear1", 0, 10);
        this->m_a("head.ear2", 6, 10);
        this->a = new brs(this, 26, 24);
        this->a->m_a(-1.0f, 5.5f, -3.7f, 2, 1, 7);
        this->a->m_a(3.0f, 17.5f, 3.7f);
        this->a->i = true;
        this->m_a(this->a, 0.0f, 0.0f, 0.0f);
        this->b = new brs(this, 8, 24);
        this->b->m_a(-1.0f, 5.5f, -3.7f, 2, 1, 7);
        this->b->m_a(-3.0f, 17.5f, 3.7f);
        this->b->i = true;
        this->m_a(this->b, 0.0f, 0.0f, 0.0f);
        this->c = new brs(this, 30, 15);
        this->c->m_a(-1.0f, 0.0f, 0.0f, 2, 4, 5);
        this->c->m_a(3.0f, 17.5f, 3.7f);
        this->c->i = true;
        this->m_a(this->c, -0.34906584f, 0.0f, 0.0f);
        this->d = new brs(this, 16, 15);
        this->d->m_a(-1.0f, 0.0f, 0.0f, 2, 4, 5);
        this->d->m_a(-3.0f, 17.5f, 3.7f);
        this->d->i = true;
        this->m_a(this->d, -0.34906584f, 0.0f, 0.0f);
        this->e = new brs(this, 0, 0);
        this->e->m_a(-3.0f, -2.0f, -10.0f, 6, 5, 10);
        this->e->m_a(0.0f, 19.0f, 8.0f);
        this->e->i = true;
        this->m_a(this->e, -0.34906584f, 0.0f, 0.0f);
        this->f = new brs(this, 8, 15);
        this->f->m_a(-1.0f, 0.0f, -1.0f, 2, 7, 2);
        this->f->m_a(3.0f, 17.0f, -1.0f);
        this->f->i = true;
        this->m_a(this->f, -0.17453292f, 0.0f, 0.0f);
        this->g = new brs(this, 0, 15);
        this->g->m_a(-1.0f, 0.0f, -1.0f, 2, 7, 2);
        this->g->m_a(-3.0f, 17.0f, -1.0f);
        this->g->i = true;
        this->m_a(this->g, -0.17453292f, 0.0f, 0.0f);
        this->h = new brs(this, 32, 0);
        this->h->m_a(-2.5f, -4.0f, -5.0f, 5, 4, 5);
        this->h->m_a(0.0f, 16.0f, -1.0f);
        this->h->i = true;
        this->m_a(this->h, 0.0f, 0.0f, 0.0f);
        this->i = new brs(this, 52, 0);
        this->i->m_a(-2.5f, -9.0f, -1.0f, 2, 5, 1);
        this->i->m_a(0.0f, 16.0f, -1.0f);
        this->i->i = true;
        this->m_a(this->i, 0.0f, -0.2617994f, 0.0f);
        this->j = new brs(this, 58, 0);
        this->j->m_a(0.5f, -9.0f, -1.0f, 2, 5, 1);
        this->j->m_a(0.0f, 16.0f, -1.0f);
        this->j->i = true;
        this->m_a(this->j, 0.0f, 0.2617994f, 0.0f);
        this->k = new brs(this, 52, 6);
        this->k->m_a(-1.5f, -1.5f, 0.0f, 3, 3, 2);
        this->k->m_a(0.0f, 20.0f, 7.0f);
        this->k->i = true;
        this->m_a(this->k, -0.3490659f, 0.0f, 0.0f);
        this->l = new brs(this, 32, 9);
        this->l->m_a(-0.5f, -2.5f, -5.5f, 1, 1, 1);
        this->l->m_a(0.0f, 16.0f, -1.0f);
        this->l->i = true;
        this->m_a(this->l, 0.0f, 0.0f, 0.0f);
    }

    void m_a(brs* brs2, float f2, float f3, float f4) {
        brs2->f = f2;
        brs2->g = f3;
        brs2->h = f4;
    }

    void m_a(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        this->m_a(f2, f3, f4, f5, f6, f7, vg2);
        if (this->q) {
            float f8 = 1.5f;
            bus::m_G();
            bus::m_b(0.56666666f, 0.56666666f, 0.56666666f);
            bus::m_c(0.0f, 22.0f * f7, 2.0f * f7);
            this->h->m_a(f7);
            this->j->m_a(f7);
            this->i->m_a(f7);
            this->l->m_a(f7);
            bus::m_H();
            bus::m_G();
            bus::m_b(0.4f, 0.4f, 0.4f);
            bus::m_c(0.0f, 36.0f * f7, 0.0f);
            this->a->m_a(f7);
            this->b->m_a(f7);
            this->c->m_a(f7);
            this->d->m_a(f7);
            this->e->m_a(f7);
            this->f->m_a(f7);
            this->g->m_a(f7);
            this->k->m_a(f7);
            bus::m_H();
        } else {
            bus::m_G();
            bus::m_b(0.6f, 0.6f, 0.6f);
            bus::m_c(0.0f, 16.0f * f7, 0.0f);
            this->a->m_a(f7);
            this->b->m_a(f7);
            this->c->m_a(f7);
            this->d->m_a(f7);
            this->e->m_a(f7);
            this->f->m_a(f7);
            this->g->m_a(f7);
            this->h->m_a(f7);
            this->i->m_a(f7);
            this->j->m_a(f7);
            this->k->m_a(f7);
            this->l->m_a(f7);
            bus::m_H();
        }
    }

    void m_a(float f2, float f3, float f4, float f5, float f6, float f7, Entity* vg2) {
        float f8 = f4 - (float)vg2->tickCount;
        JavaMob* aaf2 = ((JavaMob*)vg2);
        this->l->f = f6 * (3.14159265f / 180);
        this->h->f = f6 * (3.14159265f / 180);
        this->i->f = f6 * (3.14159265f / 180);
        this->j->f = f6 * (3.14159265f / 180);
        this->l->g = f5 * (3.14159265f / 180);
        this->h->g = f5 * (3.14159265f / 180);
        this->i->g = this->l->g - 0.2617994f;
        this->j->g = this->l->g + 0.2617994f;
        this->m = rk::m_a(aaf2->hop(f8) * 3.14159265f);
        this->c->f = (this->m * 50.0f - 21.0f) * (3.14159265f / 180);
        this->d->f = (this->m * 50.0f - 21.0f) * (3.14159265f / 180);
        this->a->f = this->m * 50.0f * (3.14159265f / 180);
        this->b->f = this->m * 50.0f * (3.14159265f / 180);
        this->f->f = (this->m * -40.0f - 11.0f) * (3.14159265f / 180);
        this->g->f = (this->m * -40.0f - 11.0f) * (3.14159265f / 180);
    }

    void m_a(JavaMob* vp2, float f2, float f3, float f4) {
        bqf::m_a(vp2, f2, f3, f4);
        this->m = rk::m_a((((JavaMob*)vp2))->hop(f4) * 3.14159265f);
    }

};

class bpv: public bqf
{ // Horse
public:
    using bqf::m_a; using bqf::m_b;

    brs* a;
    brs* b;
    brs* c;
    brs* d;
    brs* e;
    brs* f;
    brs* g;
    brs* h;
    brs* i;
    brs* j;
    brs* k;
    brs* l;
    brs* m;
    brs* n;
    brs* u;
    brs* v;
    brs* w;
    brs* x;
    brs* y;
    brs* z;
    brs* A;
    brs* B;
    brs* C;
    brs* D;
    brs* E;
    brs* F;
    brs* G;
    brs* H;
    brs* I;
    brs* J;
    brs* K;
    brs* L;
    brs* M;
    brs* N;
    brs* O;
    brs* P;
    brs* Q;
    brs* R;
    brs* S;

    bpv() {
        this->s = 128;
        this->t = 128;
        this->k = new brs(this, 0, 34);
        this->k->m_a(-5.0f, -8.0f, -19.0f, 10, 10, 24);
        this->k->m_a(0.0f, 11.0f, 9.0f);
        this->l = new brs(this, 44, 0);
        this->l->m_a(-1.0f, -1.0f, 0.0f, 2, 2, 3);
        this->l->m_a(0.0f, 3.0f, 14.0f);
        this->l->f = -1.134464f;
        this->m = new brs(this, 38, 7);
        this->m->m_a(-1.5f, -2.0f, 3.0f, 3, 4, 7);
        this->m->m_a(0.0f, 3.0f, 14.0f);
        this->m->f = -1.134464f;
        this->n = new brs(this, 24, 3);
        this->n->m_a(-1.5f, -4.5f, 9.0f, 3, 4, 7);
        this->n->m_a(0.0f, 3.0f, 14.0f);
        this->n->f = -1.3962634f;
        this->u = new brs(this, 78, 29);
        this->u->m_a(-2.5f, -2.0f, -2.5f, 4, 9, 5);
        this->u->m_a(4.0f, 9.0f, 11.0f);
        this->v = new brs(this, 78, 43);
        this->v->m_a(-2.0f, 0.0f, -1.5f, 3, 5, 3);
        this->v->m_a(4.0f, 16.0f, 11.0f);
        this->w = new brs(this, 78, 51);
        this->w->m_a(-2.5f, 5.1f, -2.0f, 4, 3, 4);
        this->w->m_a(4.0f, 16.0f, 11.0f);
        this->x = new brs(this, 96, 29);
        this->x->m_a(-1.5f, -2.0f, -2.5f, 4, 9, 5);
        this->x->m_a(-4.0f, 9.0f, 11.0f);
        this->y = new brs(this, 96, 43);
        this->y->m_a(-1.0f, 0.0f, -1.5f, 3, 5, 3);
        this->y->m_a(-4.0f, 16.0f, 11.0f);
        this->z = new brs(this, 96, 51);
        this->z->m_a(-1.5f, 5.1f, -2.0f, 4, 3, 4);
        this->z->m_a(-4.0f, 16.0f, 11.0f);
        this->A = new brs(this, 44, 29);
        this->A->m_a(-1.9f, -1.0f, -2.1f, 3, 8, 4);
        this->A->m_a(4.0f, 9.0f, -8.0f);
        this->B = new brs(this, 44, 41);
        this->B->m_a(-1.9f, 0.0f, -1.6f, 3, 5, 3);
        this->B->m_a(4.0f, 16.0f, -8.0f);
        this->C = new brs(this, 44, 51);
        this->C->m_a(-2.4f, 5.1f, -2.1f, 4, 3, 4);
        this->C->m_a(4.0f, 16.0f, -8.0f);
        this->D = new brs(this, 60, 29);
        this->D->m_a(-1.1f, -1.0f, -2.1f, 3, 8, 4);
        this->D->m_a(-4.0f, 9.0f, -8.0f);
        this->E = new brs(this, 60, 41);
        this->E->m_a(-1.1f, 0.0f, -1.6f, 3, 5, 3);
        this->E->m_a(-4.0f, 16.0f, -8.0f);
        this->F = new brs(this, 60, 51);
        this->F->m_a(-1.6f, 5.1f, -2.1f, 4, 3, 4);
        this->F->m_a(-4.0f, 16.0f, -8.0f);
        this->a = new brs(this, 0, 0);
        this->a->m_a(-2.5f, -10.0f, -1.5f, 5, 5, 7);
        this->a->m_a(0.0f, 4.0f, -10.0f);
        this->a->f = 0.5235988f;
        this->b = new brs(this, 24, 18);
        this->b->m_a(-2.0f, -10.0f, -7.0f, 4, 3, 6);
        this->b->m_a(0.0f, 3.95f, -10.0f);
        this->b->f = 0.5235988f;
        this->c = new brs(this, 24, 27);
        this->c->m_a(-2.0f, -7.0f, -6.5f, 4, 2, 5);
        this->c->m_a(0.0f, 4.0f, -10.0f);
        this->c->f = 0.5235988f;
        this->a->m_a(this->b);
        this->a->m_a(this->c);
        this->d = new brs(this, 0, 0);
        this->d->m_a(0.45f, -12.0f, 4.0f, 2, 3, 1);
        this->d->m_a(0.0f, 4.0f, -10.0f);
        this->d->f = 0.5235988f;
        this->e = new brs(this, 0, 0);
        this->e->m_a(-2.45f, -12.0f, 4.0f, 2, 3, 1);
        this->e->m_a(0.0f, 4.0f, -10.0f);
        this->e->f = 0.5235988f;
        this->f = new brs(this, 0, 12);
        this->f->m_a(-2.0f, -16.0f, 4.0f, 2, 7, 1);
        this->f->m_a(0.0f, 4.0f, -10.0f);
        this->f->f = 0.5235988f;
        this->f->h = 0.2617994f;
        this->g = new brs(this, 0, 12);
        this->g->m_a(0.0f, -16.0f, 4.0f, 2, 7, 1);
        this->g->m_a(0.0f, 4.0f, -10.0f);
        this->g->f = 0.5235988f;
        this->g->h = -0.2617994f;
        this->h = new brs(this, 0, 12);
        this->h->m_a(-2.05f, -9.8f, -2.0f, 4, 14, 8);
        this->h->m_a(0.0f, 4.0f, -10.0f);
        this->h->f = 0.5235988f;
        this->G = new brs(this, 0, 34);
        this->G->m_a(-3.0f, 0.0f, 0.0f, 8, 8, 3);
        this->G->m_a(-7.5f, 3.0f, 10.0f);
        this->G->g = 1.5707964f;
        this->H = new brs(this, 0, 47);
        this->H->m_a(-3.0f, 0.0f, 0.0f, 8, 8, 3);
        this->H->m_a(4.5f, 3.0f, 10.0f);
        this->H->g = 1.5707964f;
        this->I = new brs(this, 80, 0);
        this->I->m_a(-5.0f, 0.0f, -3.0f, 10, 1, 8);
        this->I->m_a(0.0f, 2.0f, 2.0f);
        this->J = new brs(this, 106, 9);
        this->J->m_a(-1.5f, -1.0f, -3.0f, 3, 1, 2);
        this->J->m_a(0.0f, 2.0f, 2.0f);
        this->K = new brs(this, 80, 9);
        this->K->m_a(-4.0f, -1.0f, 3.0f, 8, 1, 2);
        this->K->m_a(0.0f, 2.0f, 2.0f);
        this->M = new brs(this, 74, 0);
        this->M->m_a(-0.5f, 6.0f, -1.0f, 1, 2, 2);
        this->M->m_a(5.0f, 3.0f, 2.0f);
        this->L = new brs(this, 70, 0);
        this->L->m_a(-0.5f, 0.0f, -0.5f, 1, 6, 1);
        this->L->m_a(5.0f, 3.0f, 2.0f);
        this->O = new brs(this, 74, 4);
        this->O->m_a(-0.5f, 6.0f, -1.0f, 1, 2, 2);
        this->O->m_a(-5.0f, 3.0f, 2.0f);
        this->N = new brs(this, 80, 0);
        this->N->m_a(-0.5f, 0.0f, -0.5f, 1, 6, 1);
        this->N->m_a(-5.0f, 3.0f, 2.0f);
        this->P = new brs(this, 74, 13);
        this->P->m_a(1.5f, -8.0f, -4.0f, 1, 2, 2);
        this->P->m_a(0.0f, 4.0f, -10.0f);
        this->P->f = 0.5235988f;
        this->Q = new brs(this, 74, 13);
        this->Q->m_a(-2.5f, -8.0f, -4.0f, 1, 2, 2);
        this->Q->m_a(0.0f, 4.0f, -10.0f);
        this->Q->f = 0.5235988f;
        this->R = new brs(this, 44, 10);
        this->R->m_a(2.6f, -6.0f, -6.0f, 0, 3, 16);
        this->R->m_a(0.0f, 4.0f, -10.0f);
        this->S = new brs(this, 44, 5);
        this->S->m_a(-2.6f, -6.0f, -6.0f, 0, 3, 16);
        this->S->m_a(0.0f, 4.0f, -10.0f);
        this->j = new brs(this, 58, 0);
        this->j->m_a(-1.0f, -11.5f, 5.0f, 2, 16, 4);
        this->j->m_a(0.0f, 4.0f, -10.0f);
        this->j->f = 0.5235988f;
        this->i = new brs(this, 80, 12);
        this->i->m_a(-2.5f, -10.1f, -7.0f, 5, 5, 12, 0.2f);
        this->i->m_a(0.0f, 4.0f, -10.0f);
        this->i->f = 0.5235988f;
    }

    void m_a(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        JavaMob* aao2 = ((JavaMob*)vg2);
        float f8 = aao2->grazing(0.0f);
        bool bl2 = aao2->isBaby();
        bool bl3 = !bl2 && aao2->saddled();
        bool bl4 = aao2->hasChest();
        bool bl5 = !bl2 && bl4 && aao2->hasChest();
        float f9 = aao2->size();
        bool bl6 = aao2->ridden();
        if (bl3) {
            this->i->m_a(f7);
            this->I->m_a(f7);
            this->J->m_a(f7);
            this->K->m_a(f7);
            this->L->m_a(f7);
            this->M->m_a(f7);
            this->N->m_a(f7);
            this->O->m_a(f7);
            this->P->m_a(f7);
            this->Q->m_a(f7);
            if (bl6) {
                this->R->m_a(f7);
                this->S->m_a(f7);
            }
        }
        if (bl2) {
            bus::m_G();
            bus::m_b(f9, 0.5f + f9 * 0.5f, f9);
            bus::m_c(0.0f, 0.95f * (1.0f - f9), 0.0f);
        }
        this->u->m_a(f7);
        this->v->m_a(f7);
        this->w->m_a(f7);
        this->x->m_a(f7);
        this->y->m_a(f7);
        this->z->m_a(f7);
        this->A->m_a(f7);
        this->B->m_a(f7);
        this->C->m_a(f7);
        this->D->m_a(f7);
        this->E->m_a(f7);
        this->F->m_a(f7);
        if (bl2) {
            bus::m_H();
            bus::m_G();
            bus::m_b(f9, f9, f9);
            bus::m_c(0.0f, 1.35f * (1.0f - f9), 0.0f);
        }
        this->k->m_a(f7);
        this->l->m_a(f7);
        this->m->m_a(f7);
        this->n->m_a(f7);
        this->h->m_a(f7);
        this->j->m_a(f7);
        if (bl2) {
            bus::m_H();
            bus::m_G();
            float f10 = 0.5f + f9 * f9 * 0.5f;
            bus::m_b(f10, f10, f10);
            if (f8 <= 0.0f) {
                bus::m_c(0.0f, 1.35f * (1.0f - f9), 0.0f);
            } else {
                bus::m_c(0.0f, 0.9f * (1.0f - f9) * f8 + 1.35f * (1.0f - f9) * (1.0f - f8), 0.15f * (1.0f - f9) * f8);
            }
        }
        if (bl4) {
            this->f->m_a(f7);
            this->g->m_a(f7);
        } else {
            this->d->m_a(f7);
            this->e->m_a(f7);
        }
        this->a->m_a(f7);
        if (bl2) {
            bus::m_H();
        }
        if (bl5) {
            this->G->m_a(f7);
            this->H->m_a(f7);
        }
    }

    float m_a(float f2, float f3, float f4) {
        float f5;
        for (f5 = f3 - f2; f5 < -180.0f; f5 += 360.0f) {
        }
        while (f5 >= 180.0f) {
            f5 -= 360.0f;
        }
        return f2 + f4 * f5;
    }

    void m_a(JavaMob* vp2, float f2, float f3, float f4) {
        bqf::m_a(vp2, f2, f3, f4);
        float f5 = this->m_a(vp2->yBodyRotO, vp2->yBodyRot, f4);
        float f6 = this->m_a(vp2->yRotO, vp2->yRot, f4);
        float f7 = vp2->xRotO + (vp2->xRot - vp2->xRotO) * f4;
        float f8 = f6 - f5;
        float f9 = f7 * (3.14159265f / 180);
        if (f8 > 20.0f) {
            f8 = 20.0f;
        }
        if (f8 < -20.0f) {
            f8 = -20.0f;
        }
        if (f3 > 0.2f) {
            f9 += rk::m_b(f2 * 0.4f) * 0.15f * f3;
        }
        JavaMob* aao2 = ((JavaMob*)vp2);
        float f10 = aao2->grazing(f4);
        float f11 = aao2->rearing(f4);
        float f12 = 1.0f - f11;
        float f13 = aao2->mouth(f4);
        bool bl2 = aao2->tailWag();
        bool bl3 = aao2->saddled();
        bool bl4 = aao2->ridden();
        float f14 = (float)vp2->tickCount + f4;
        float f15 = rk::m_b(f2 * 0.6662f + 3.14159265f);
        float f16 = f15 * 0.8f * f3;
        this->a->d = 4.0f;
        this->a->e = -10.0f;
        this->l->d = 3.0f;
        this->m->e = 14.0f;
        this->H->d = 3.0f;
        this->H->e = 10.0f;
        this->k->f = 0.0f;
        this->a->f = 0.5235988f + f9;
        this->a->g = f8 * (3.14159265f / 180);
        this->a->f = f11 * (0.2617994f + f9) + f10 * 2.1816616f + (1.0f - fmaxf(f11, f10)) * this->a->f;
        this->a->g = f11 * f8 * (3.14159265f / 180) + (1.0f - fmaxf(f11, f10)) * this->a->g;
        this->a->d = f11 * -6.0f + f10 * 11.0f + (1.0f - fmaxf(f11, f10)) * this->a->d;
        this->a->e = f11 * -1.0f + f10 * -10.0f + (1.0f - fmaxf(f11, f10)) * this->a->e;
        this->l->d = f11 * 9.0f + f12 * this->l->d;
        this->m->e = f11 * 18.0f + f12 * this->m->e;
        this->H->d = f11 * 5.5f + f12 * this->H->d;
        this->H->e = f11 * 15.0f + f12 * this->H->e;
        this->k->f = f11 * -0.7853982f + f12 * this->k->f;
        this->d->d = this->a->d;
        this->e->d = this->a->d;
        this->f->d = this->a->d;
        this->g->d = this->a->d;
        this->h->d = this->a->d;
        this->b->d = 0.02f;
        this->c->d = 0.0f;
        this->j->d = this->a->d;
        this->d->e = this->a->e;
        this->e->e = this->a->e;
        this->f->e = this->a->e;
        this->g->e = this->a->e;
        this->h->e = this->a->e;
        this->b->e = 0.02f - f13;
        this->c->e = f13;
        this->j->e = this->a->e;
        this->d->f = this->a->f;
        this->e->f = this->a->f;
        this->f->f = this->a->f;
        this->g->f = this->a->f;
        this->h->f = this->a->f;
        this->b->f = -0.09424778f * f13;
        this->c->f = 0.15707964f * f13;
        this->j->f = this->a->f;
        this->d->g = this->a->g;
        this->e->g = this->a->g;
        this->f->g = this->a->g;
        this->g->g = this->a->g;
        this->h->g = this->a->g;
        this->b->g = 0.0f;
        this->c->g = 0.0f;
        this->j->g = this->a->g;
        this->G->f = f16 / 5.0f;
        this->H->f = -f16 / 5.0f;
        float f17 = 0.2617994f * f11;
        float f18 = rk::m_b(f14 * 0.6f + 3.14159265f);
        this->A->d = -2.0f * f11 + 9.0f * f12;
        this->A->e = -2.0f * f11 + -8.0f * f12;
        this->D->d = this->A->d;
        this->D->e = this->A->e;
        this->v->d = this->u->d + rk::m_a(1.5707964f + f17 + f12 * -f15 * 0.5f * f3) * 7.0f;
        this->v->e = this->u->e + rk::m_b(-1.5707964f + f17 + f12 * -f15 * 0.5f * f3) * 7.0f;
        this->y->d = this->x->d + rk::m_a(1.5707964f + f17 + f12 * f15 * 0.5f * f3) * 7.0f;
        this->y->e = this->x->e + rk::m_b(-1.5707964f + f17 + f12 * f15 * 0.5f * f3) * 7.0f;
        float f19 = (-1.0471976f + f18) * f11 + f16 * f12;
        float f20 = (-1.0471976f - f18) * f11 + -f16 * f12;
        this->B->d = this->A->d + rk::m_a(1.5707964f + f19) * 7.0f;
        this->B->e = this->A->e + rk::m_b(-1.5707964f + f19) * 7.0f;
        this->E->d = this->D->d + rk::m_a(1.5707964f + f20) * 7.0f;
        this->E->e = this->D->e + rk::m_b(-1.5707964f + f20) * 7.0f;
        this->u->f = f17 + -f15 * 0.5f * f3 * f12;
        this->w->f = this->v->f = -0.08726646f * f11 + (-f15 * 0.5f * f3 - fmaxf(0.0f, f15 * 0.5f * f3)) * f12;
        this->x->f = f17 + f15 * 0.5f * f3 * f12;
        this->z->f = this->y->f = -0.08726646f * f11 + (f15 * 0.5f * f3 - fmaxf(0.0f, -f15 * 0.5f * f3)) * f12;
        this->A->f = f19;
        this->C->f = this->B->f = (this->A->f + 3.14159265f * fmaxf(0.0f, 0.2f + f18 * 0.2f)) * f11 + (f16 + fmaxf(0.0f, f15 * 0.5f * f3)) * f12;
        this->D->f = f20;
        this->F->f = this->E->f = (this->D->f + 3.14159265f * fmaxf(0.0f, 0.2f - f18 * 0.2f)) * f11 + (-f16 + fmaxf(0.0f, -f15 * 0.5f * f3)) * f12;
        this->w->d = this->v->d;
        this->w->e = this->v->e;
        this->z->d = this->y->d;
        this->z->e = this->y->e;
        this->C->d = this->B->d;
        this->C->e = this->B->e;
        this->F->d = this->E->d;
        this->F->e = this->E->e;
        if (bl3) {
            this->I->d = f11 * 0.5f + f12 * 2.0f;
            this->I->e = f11 * 11.0f + f12 * 2.0f;
            this->J->d = this->I->d;
            this->K->d = this->I->d;
            this->L->d = this->I->d;
            this->N->d = this->I->d;
            this->M->d = this->I->d;
            this->O->d = this->I->d;
            this->G->d = this->H->d;
            this->J->e = this->I->e;
            this->K->e = this->I->e;
            this->L->e = this->I->e;
            this->N->e = this->I->e;
            this->M->e = this->I->e;
            this->O->e = this->I->e;
            this->G->e = this->H->e;
            this->I->f = this->k->f;
            this->J->f = this->k->f;
            this->K->f = this->k->f;
            this->R->d = this->a->d;
            this->S->d = this->a->d;
            this->i->d = this->a->d;
            this->P->d = this->a->d;
            this->Q->d = this->a->d;
            this->R->e = this->a->e;
            this->S->e = this->a->e;
            this->i->e = this->a->e;
            this->P->e = this->a->e;
            this->Q->e = this->a->e;
            this->R->f = f9;
            this->S->f = f9;
            this->i->f = this->a->f;
            this->P->f = this->a->f;
            this->Q->f = this->a->f;
            this->i->g = this->a->g;
            this->P->g = this->a->g;
            this->R->g = this->a->g;
            this->Q->g = this->a->g;
            this->S->g = this->a->g;
            if (bl4) {
                this->L->f = -1.0471976f;
                this->M->f = -1.0471976f;
                this->N->f = -1.0471976f;
                this->O->f = -1.0471976f;
                this->L->h = 0.0f;
                this->M->h = 0.0f;
                this->N->h = 0.0f;
                this->O->h = 0.0f;
            } else {
                this->L->f = f16 / 3.0f;
                this->M->f = f16 / 3.0f;
                this->N->f = f16 / 3.0f;
                this->O->f = f16 / 3.0f;
                this->L->h = f16 / 5.0f;
                this->M->h = f16 / 5.0f;
                this->N->h = -f16 / 5.0f;
                this->O->h = -f16 / 5.0f;
            }
        }
        if ((f17 = -1.3089969f + f3 * 1.5f) > 0.0f) {
            f17 = 0.0f;
        }
        if (bl2) {
            this->l->g = rk::m_b(f14 * 0.7f);
            f17 = 0.0f;
        } else {
            this->l->g = 0.0f;
        }
        this->m->g = this->l->g;
        this->n->g = this->l->g;
        this->m->d = this->l->d;
        this->n->d = this->l->d;
        this->m->e = this->l->e;
        this->n->e = this->l->e;
        this->l->f = f17;
        this->m->f = f17;
        this->n->f = -0.2617994f + f17;
    }

};

class bqc: public bqm
{ // Llama
public:
    using bqm::m_a; using bqm::m_b;

    brs* i;
    brs* j;

    bqc(float f2): bqm(15, f2) {
        this->s = 128;
        this->t = 64;
        this->a = new brs(this, 0, 0);
        this->a->m_a(-2.0f, -14.0f, -10.0f, 4, 4, 9, f2);
        this->a->m_a(0.0f, 7.0f, -6.0f);
        this->a->m_a(0, 14)->m_a(-4.0f, -16.0f, -6.0f, 8, 18, 6, f2);
        this->a->m_a(17, 0)->m_a(-4.0f, -19.0f, -4.0f, 3, 3, 2, f2);
        this->a->m_a(17, 0)->m_a(1.0f, -19.0f, -4.0f, 3, 3, 2, f2);
        this->b = new brs(this, 29, 0);
        this->b->m_a(-6.0f, -10.0f, -7.0f, 12, 18, 10, f2);
        this->b->m_a(0.0f, 5.0f, 2.0f);
        this->i = new brs(this, 45, 28);
        this->i->m_a(-3.0f, 0.0f, 0.0f, 8, 8, 3, f2);
        this->i->m_a(-8.5f, 3.0f, 3.0f);
        this->i->g = 1.5707964f;
        this->j = new brs(this, 45, 41);
        this->j->m_a(-3.0f, 0.0f, 0.0f, 8, 8, 3, f2);
        this->j->m_a(5.5f, 3.0f, 3.0f);
        this->j->g = 1.5707964f;
        int n2 = 4;
        int n3 = 14;
        this->c = new brs(this, 29, 29);
        this->c->m_a(-2.0f, 0.0f, -2.0f, 4, 14, 4, f2);
        this->c->m_a(-2.5f, 10.0f, 6.0f);
        this->d = new brs(this, 29, 29);
        this->d->m_a(-2.0f, 0.0f, -2.0f, 4, 14, 4, f2);
        this->d->m_a(2.5f, 10.0f, 6.0f);
        this->e = new brs(this, 29, 29);
        this->e->m_a(-2.0f, 0.0f, -2.0f, 4, 14, 4, f2);
        this->e->m_a(-2.5f, 10.0f, -4.0f);
        this->f = new brs(this, 29, 29);
        this->f->m_a(-2.0f, 0.0f, -2.0f, 4, 14, 4, f2);
        this->f->m_a(2.5f, 10.0f, -4.0f);
        this->c->c -= 1.0f;
        this->d->c += 1.0f;
        this->c->e += 0.0f;
        this->d->e += 0.0f;
        this->e->c -= 1.0f;
        this->f->c += 1.0f;
        this->e->e -= 1.0f;
        this->f->e -= 1.0f;
        this->h += 2.0f;
    }

    void m_a(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        JavaMob* aan2 = ((JavaMob*)vg2);
        bool bl2 = !aan2->isBaby() && aan2->hasChest();
        this->m_a(f2, f3, f4, f5, f6, f7, vg2);
        if (this->q) {
            float f8 = 2.0f;
            bus::m_G();
            bus::m_c(0.0f, this->g * f7, this->h * f7);
            bus::m_H();
            bus::m_G();
            float f9 = 0.7f;
            bus::m_b(0.71428573f, 0.64935064f, 0.7936508f);
            bus::m_c(0.0f, 21.0f * f7, 0.22f);
            this->a->m_a(f7);
            bus::m_H();
            bus::m_G();
            float f10 = 1.1f;
            bus::m_b(0.625f, 0.45454544f, 0.45454544f);
            bus::m_c(0.0f, 33.0f * f7, 0.0f);
            this->b->m_a(f7);
            bus::m_H();
            bus::m_G();
            bus::m_b(0.45454544f, 0.41322312f, 0.45454544f);
            bus::m_c(0.0f, 33.0f * f7, 0.0f);
            this->c->m_a(f7);
            this->d->m_a(f7);
            this->e->m_a(f7);
            this->f->m_a(f7);
            bus::m_H();
        } else {
            this->a->m_a(f7);
            this->b->m_a(f7);
            this->c->m_a(f7);
            this->d->m_a(f7);
            this->e->m_a(f7);
            this->f->m_a(f7);
        }
        if (bl2) {
            this->i->m_a(f7);
            this->j->m_a(f7);
        }
    }

};

class brg: public bqf
{ // Villager
public:
    using bqf::m_a; using bqf::m_b;

    brs* a;
    brs* b;
    brs* c;
    brs* d;
    brs* e;
    brs* f;

    brg(float f2): brg(f2, 0.0f, 64, 64) {
    }

    brg(float f2, float f3, int n2, int n3) {
        this->a = (new brs(this))->m_b(n2, n3);
        this->a->m_a(0.0f, 0.0f + f3, 0.0f);
        this->a->m_a(0, 0)->m_a(-4.0f, -10.0f, -4.0f, 8, 10, 8, f2);
        this->f = (new brs(this))->m_b(n2, n3);
        this->f->m_a(0.0f, f3 - 2.0f, 0.0f);
        this->f->m_a(24, 0)->m_a(-1.0f, -1.0f, -6.0f, 2, 4, 2, f2);
        this->a->m_a(this->f);
        this->b = (new brs(this))->m_b(n2, n3);
        this->b->m_a(0.0f, 0.0f + f3, 0.0f);
        this->b->m_a(16, 20)->m_a(-4.0f, 0.0f, -3.0f, 8, 12, 6, f2);
        this->b->m_a(0, 38)->m_a(-4.0f, 0.0f, -3.0f, 8, 18, 6, f2 + 0.5f);
        this->c = (new brs(this))->m_b(n2, n3);
        this->c->m_a(0.0f, 0.0f + f3 + 2.0f, 0.0f);
        this->c->m_a(44, 22)->m_a(-8.0f, -2.0f, -2.0f, 4, 8, 4, f2);
        this->c->m_a(44, 22)->m_a(4.0f, -2.0f, -2.0f, 4, 8, 4, f2);
        this->c->m_a(40, 38)->m_a(-4.0f, 2.0f, -2.0f, 8, 4, 4, f2);
        this->d = (new brs(this, 0, 22))->m_b(n2, n3);
        this->d->m_a(-2.0f, 12.0f + f3, 0.0f);
        this->d->m_a(-2.0f, 0.0f, -2.0f, 4, 12, 4, f2);
        this->e = (new brs(this, 0, 22))->m_b(n2, n3);
        this->e->i = true;
        this->e->m_a(2.0f, 12.0f + f3, 0.0f);
        this->e->m_a(-2.0f, 0.0f, -2.0f, 4, 12, 4, f2);
    }

    void m_a(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        this->m_a(f2, f3, f4, f5, f6, f7, vg2);
        this->a->m_a(f7);
        this->b->m_a(f7);
        this->d->m_a(f7);
        this->e->m_a(f7);
        this->c->m_a(f7);
    }

    void m_a(float f2, float f3, float f4, float f5, float f6, float f7, Entity* vg2) {
        this->a->g = f5 * (3.14159265f / 180);
        this->a->f = f6 * (3.14159265f / 180);
        this->c->d = 3.0f;
        this->c->e = -1.0f;
        this->c->f = -0.75f;
        this->d->f = rk::m_b(f2 * 0.6662f) * 1.4f * f3 * 0.5f;
        this->e->f = rk::m_b(f2 * 0.6662f + 3.14159265f) * 1.4f * f3 * 0.5f;
        this->d->g = 0.0f;
        this->e->g = 0.0f;
    }

};

class bri: public brg
{ // Witch
public:
    using brg::m_a; using brg::m_b;

    bool g;
    brs* h;
    brs* i;

    bri(float f2): brg(f2, 0.0f, 64, 128) {
        this->h = (new brs(this))->m_b(64, 128);
        this->h->m_a(0.0f, -2.0f, 0.0f);
        this->h->m_a(0, 0)->m_a(0.0f, 3.0f, -6.75f, 1, 1, 1, -0.25f);
        this->f->m_a(this->h);
        this->i = (new brs(this))->m_b(64, 128);
        this->i->m_a(-5.0f, -10.03125f, -5.0f);
        this->i->m_a(0, 64)->m_a(0.0f, 0.0f, 0.0f, 10, 2, 10);
        this->a->m_a(this->i);
        brs* brs2 = (new brs(this))->m_b(64, 128);
        brs2->m_a(1.75f, -4.0f, 2.0f);
        brs2->m_a(0, 76)->m_a(0.0f, 0.0f, 0.0f, 7, 4, 7);
        brs2->f = -0.05235988f;
        brs2->h = 0.02617994f;
        this->i->m_a(brs2);
        brs* brs3 = (new brs(this))->m_b(64, 128);
        brs3->m_a(1.75f, -4.0f, 2.0f);
        brs3->m_a(0, 87)->m_a(0.0f, 0.0f, 0.0f, 4, 4, 4);
        brs3->f = -0.10471976f;
        brs3->h = 0.05235988f;
        brs2->m_a(brs3);
        brs* brs4 = (new brs(this))->m_b(64, 128);
        brs4->m_a(1.75f, -2.0f, 2.0f);
        brs4->m_a(0, 95)->m_a(0.0f, 0.0f, 0.0f, 1, 2, 1, 0.25f);
        brs4->f = -0.20943952f;
        brs4->h = 0.10471976f;
        brs3->m_a(brs4);
    }

    void m_a(float f2, float f3, float f4, float f5, float f6, float f7, Entity* vg2) {
        brg::m_a(f2, f3, f4, f5, f6, f7, vg2);
        this->f->o = 0.0f;
        this->f->p = 0.0f;
        this->f->q = 0.0f;
        float f8 = 0.01f * (float)(vg2->entityId % 10);
        this->f->f = rk::m_a((float)vg2->tickCount * f8) * 4.5f * (3.14159265f / 180);
        this->f->g = 0.0f;
        this->f->h = rk::m_b((float)vg2->tickCount * f8) * 2.5f * (3.14159265f / 180);
        if (this->g) {
            this->f->f = -0.9f;
            this->f->q = -0.09375f;
            this->f->p = 0.1875f;
        }
    }

};

class brf: public bqf
{ // IronGolem
public:
    using bqf::m_a; using bqf::m_b;

    brs* a;
    brs* b;
    brs* c;
    brs* d;
    brs* e;
    brs* f;

    brf(): brf(0.0f) {
    }

    brf(float f2): brf(f2, -7.0f) {
    }

    brf(float f2, float f3) {
        int n2 = 128;
        int n3 = 128;
        this->a = (new brs(this))->m_b(128, 128);
        this->a->m_a(0.0f, 0.0f + f3, -2.0f);
        this->a->m_a(0, 0)->m_a(-4.0f, -12.0f, -5.5f, 8, 10, 8, f2);
        this->a->m_a(24, 0)->m_a(-1.0f, -5.0f, -7.5f, 2, 4, 2, f2);
        this->b = (new brs(this))->m_b(128, 128);
        this->b->m_a(0.0f, 0.0f + f3, 0.0f);
        this->b->m_a(0, 40)->m_a(-9.0f, -2.0f, -6.0f, 18, 12, 11, f2);
        this->b->m_a(0, 70)->m_a(-4.5f, 10.0f, -3.0f, 9, 5, 6, f2 + 0.5f);
        this->c = (new brs(this))->m_b(128, 128);
        this->c->m_a(0.0f, -7.0f, 0.0f);
        this->c->m_a(60, 21)->m_a(-13.0f, -2.5f, -3.0f, 4, 30, 6, f2);
        this->d = (new brs(this))->m_b(128, 128);
        this->d->m_a(0.0f, -7.0f, 0.0f);
        this->d->m_a(60, 58)->m_a(9.0f, -2.5f, -3.0f, 4, 30, 6, f2);
        this->e = (new brs(this, 0, 22))->m_b(128, 128);
        this->e->m_a(-4.0f, 18.0f + f3, 0.0f);
        this->e->m_a(37, 0)->m_a(-3.5f, -3.0f, -3.0f, 6, 16, 5, f2);
        this->f = (new brs(this, 0, 22))->m_b(128, 128);
        this->f->i = true;
        this->f->m_a(60, 0)->m_a(5.0f, 18.0f + f3, 0.0f);
        this->f->m_a(-3.5f, -3.0f, -3.0f, 6, 16, 5, f2);
    }

    void m_a(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        this->m_a(f2, f3, f4, f5, f6, f7, vg2);
        this->a->m_a(f7);
        this->b->m_a(f7);
        this->e->m_a(f7);
        this->f->m_a(f7);
        this->c->m_a(f7);
        this->d->m_a(f7);
    }

    void m_a(float f2, float f3, float f4, float f5, float f6, float f7, Entity* vg2) {
        this->a->g = f5 * (3.14159265f / 180);
        this->a->f = f6 * (3.14159265f / 180);
        this->e->f = -1.5f * this->m_a(f2, 13.0f) * f3;
        this->f->f = 1.5f * this->m_a(f2, 13.0f) * f3;
        this->e->g = 0.0f;
        this->f->g = 0.0f;
    }

    void m_a(JavaMob* vp2, float f2, float f3, float f4) {
        JavaMob* aak2 = ((JavaMob*)vp2);
        int n2 = aak2->punching();
        if (n2 > 0) {
            this->c->f = -2.0f + 1.5f * this->m_a((float)n2 - f4, 10.0f);
            this->d->f = -2.0f + 1.5f * this->m_a((float)n2 - f4, 10.0f);
        } else {
            int n3 = aak2->flowering();
            if (n3 > 0) {
                this->c->f = -0.8f + 0.025f * this->m_a(n3, 70.0f);
                this->d->f = 0.0f;
            } else {
                this->c->f = (-0.2f + 1.5f * this->m_a(f2, 13.0f)) * f3;
                this->d->f = (-0.2f - 1.5f * this->m_a(f2, 13.0f)) * f3;
            }
        }
    }

    float m_a(float f2, float f3) {
        return (fabsf(fmodf(f2, f3) - f3 * 0.5f) - f3 * 0.25f) / (f3 * 0.25f);
    }

};

class bqz: public bqf
{ // SnowMan
public:
    using bqf::m_a; using bqf::m_b;

    brs* a;
    brs* b;
    brs* c;
    brs* d;
    brs* e;

    bqz() {
        float f2 = 4.0f;
        float f3 = 0.0f;
        this->c = (new brs(this, 0, 0))->m_b(64, 64);
        this->c->m_a(-4.0f, -8.0f, -4.0f, 8, 8, 8, -0.5f);
        this->c->m_a(0.0f, 4.0f, 0.0f);
        this->d = (new brs(this, 32, 0))->m_b(64, 64);
        this->d->m_a(-1.0f, 0.0f, -1.0f, 12, 2, 2, -0.5f);
        this->d->m_a(0.0f, 6.0f, 0.0f);
        this->e = (new brs(this, 32, 0))->m_b(64, 64);
        this->e->m_a(-1.0f, 0.0f, -1.0f, 12, 2, 2, -0.5f);
        this->e->m_a(0.0f, 6.0f, 0.0f);
        this->a = (new brs(this, 0, 16))->m_b(64, 64);
        this->a->m_a(-5.0f, -10.0f, -5.0f, 10, 10, 10, -0.5f);
        this->a->m_a(0.0f, 13.0f, 0.0f);
        this->b = (new brs(this, 0, 36))->m_b(64, 64);
        this->b->m_a(-6.0f, -12.0f, -6.0f, 12, 12, 12, -0.5f);
        this->b->m_a(0.0f, 24.0f, 0.0f);
    }

    void m_a(float f2, float f3, float f4, float f5, float f6, float f7, Entity* vg2) {
        bqf::m_a(f2, f3, f4, f5, f6, f7, vg2);
        this->c->g = f5 * (3.14159265f / 180);
        this->c->f = f6 * (3.14159265f / 180);
        this->a->g = f5 * (3.14159265f / 180) * 0.25f;
        float f8 = rk::m_a(this->a->g);
        float f9 = rk::m_b(this->a->g);
        this->d->h = 1.0f;
        this->e->h = -1.0f;
        this->d->g = 0.0f + this->a->g;
        this->e->g = 3.14159265f + this->a->g;
        this->d->c = f9 * 5.0f;
        this->d->e = -f8 * 5.0f;
        this->e->c = -f9 * 5.0f;
        this->e->e = f8 * 5.0f;
    }

    void m_a(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        this->m_a(f2, f3, f4, f5, f6, f7, vg2);
        this->a->m_a(f7);
        this->b->m_a(f7);
        this->c->m_a(f7);
        this->d->m_a(f7);
        this->e->m_a(f7);
    }

};

class bqy: public bqf
{ // Slime
public:
    using bqf::m_a; using bqf::m_b;

    brs* a;
    brs* b;
    brs* c;
    brs* d;

    bqy(int n2) {
        this->b = this->c = this->d = NULL; // the slime's outer shell has no eyes
        if (n2 > 0) {
            this->a = new brs(this, 0, n2);
            this->a->m_a(-3.0f, 17.0f, -3.0f, 6, 6, 6);
            this->b = new brs(this, 32, 0);
            this->b->m_a(-3.25f, 18.0f, -3.5f, 2, 2, 2);
            this->c = new brs(this, 32, 4);
            this->c->m_a(1.25f, 18.0f, -3.5f, 2, 2, 2);
            this->d = new brs(this, 32, 8);
            this->d->m_a(0.0f, 21.0f, -3.5f, 1, 1, 1);
        } else {
            this->a = new brs(this, 0, n2);
            this->a->m_a(-4.0f, 16.0f, -4.0f, 8, 8, 8);
        }
    }

    void m_a(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        this->m_a(f2, f3, f4, f5, f6, f7, vg2);
        bus::m_c(0.0f, 0.001f, 0.0f);
        this->a->m_a(f7);
        if (this->b != NULL) {
            this->b->m_a(f7);
            this->c->m_a(f7);
            this->d->m_a(f7);
        }
    }

};

class bqu: public bqf
{ // Silverfish
public:
    using bqf::m_a; using bqf::m_b;

    brs* a[24] = {};
    brs* b[24] = {};
    float c[7];

    bqu() {

        static const int d[7][3] = {{3, 2, 2}, {4, 3, 2}, {6, 4, 3}, {3, 3, 3}, {2, 2, 3}, {2, 1, 2}, {1, 1, 2}}, e[7][2] = {{0, 0}, {0, 4}, {0, 9}, {0, 16}, {0, 22}, {11, 0}, {13, 4}};
        float f2 = -3.5f;
        for (int i2 = 0; i2 < 7; ++i2) {
            this->a[i2] = new brs(this, e[i2][0], e[i2][1]);
            this->a[i2]->m_a((float)d[i2][0] * -0.5f, 0.0f, (float)d[i2][2] * -0.5f, d[i2][0], d[i2][1], d[i2][2]);
            this->a[i2]->m_a(0.0f, 24 - d[i2][1], f2);
            this->c[i2] = f2;
            if (i2 >= 7 - 1) continue;
            f2 += (float)(d[i2][2] + d[i2 + 1][2]) * 0.5f;
        }

        this->b[0] = new brs(this, 20, 0);
        this->b[0]->m_a(-5.0f, 0.0f, (float)d[2][2] * -0.5f, 10, 8, d[2][2]);
        this->b[0]->m_a(0.0f, 16.0f, this->c[2]);
        this->b[1] = new brs(this, 20, 11);
        this->b[1]->m_a(-3.0f, 0.0f, (float)d[4][2] * -0.5f, 6, 4, d[4][2]);
        this->b[1]->m_a(0.0f, 20.0f, this->c[4]);
        this->b[2] = new brs(this, 20, 18);
        this->b[2]->m_a(-3.0f, 0.0f, (float)d[4][2] * -0.5f, 6, 5, d[1][2]);
        this->b[2]->m_a(0.0f, 19.0f, this->c[1]);
    }

    void m_a(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        this->m_a(f2, f3, f4, f5, f6, f7, vg2);
        for (int bi = 0; bi < (int)(sizeof(this->a) / sizeof(this->a[0])) && this->a[bi]; ++bi) { brs* brs2 = this->a[bi];
            brs2->m_a(f7);
        }
        for (int bi = 0; bi < (int)(sizeof(this->b) / sizeof(this->b[0])) && this->b[bi]; ++bi) { brs* brs2 = this->b[bi];
            brs2->m_a(f7);
        }
    }

    void m_a(float f2, float f3, float f4, float f5, float f6, float f7, Entity* vg2) {
        for (int i2 = 0; i2 < 7; ++i2) {
            this->a[i2]->g = rk::m_b(f4 * 0.9f + (float)i2 * 0.15f * 3.14159265f) * 3.14159265f * 0.05f * (float)(1 + fabsf(i2 - 2));
            this->a[i2]->c = rk::m_a(f4 * 0.9f + (float)i2 * 0.15f * 3.14159265f) * 3.14159265f * 0.2f * (float)fabsf(i2 - 2);
        }
        this->b[0]->g = this->a[2]->g;
        this->b[1]->g = this->a[4]->g;
        this->b[1]->c = this->a[4]->c;
        this->b[2]->g = this->a[1]->g;
        this->b[2]->c = this->a[1]->c;
    }

};

class bpr: public bqf
{ // Endermite
public:
    using bqf::m_a; using bqf::m_b;

    brs* d[24] = {};

    bpr() {
        static const int a[4][3] = {{4, 3, 2}, {6, 4, 5}, {3, 3, 1}, {1, 2, 1}}, b[4][2] = {{0, 0}, {0, 5}, {0, 14}, {0, 18}};
        float f2 = -3.5f;
        for (int i2 = 0; i2 < 4; ++i2) {
            this->d[i2] = new brs(this, b[i2][0], b[i2][1]);
            this->d[i2]->m_a((float)a[i2][0] * -0.5f, 0.0f, (float)a[i2][2] * -0.5f, a[i2][0], a[i2][1], a[i2][2]);
            this->d[i2]->m_a(0.0f, 24 - a[i2][1], f2);
            if (i2 >= 4 - 1) continue;
            f2 += (float)(a[i2][2] + a[i2 + 1][2]) * 0.5f;
        }
    }

    void m_a(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        this->m_a(f2, f3, f4, f5, f6, f7, vg2);
        for (int bi = 0; bi < (int)(sizeof(this->d) / sizeof(this->d[0])) && this->d[bi]; ++bi) { brs* brs2 = this->d[bi];
            brs2->m_a(f7);
        }
    }

    void m_a(float f2, float f3, float f4, float f5, float f6, float f7, Entity* vg2) {
        for (int i2 = 0; i2 < 4; ++i2) {
            this->d[i2]->g = rk::m_b(f4 * 0.9f + (float)i2 * 0.15f * 3.14159265f) * 3.14159265f * 0.01f * (float)(1 + fabsf(i2 - 2));
            this->d[i2]->c = rk::m_a(f4 * 0.9f + (float)i2 * 0.15f * 3.14159265f) * 3.14159265f * 0.1f * (float)fabsf(i2 - 2);
        }
    }

};

class bpu: public bqf
{ // Guardian
public:
    using bqf::m_a; using bqf::m_b;

    brs* a;
    brs* b;
    brs* c[24] = {};
    brs* d[24] = {};

    bpu() {
        this->s = 64;
        this->t = 64;

        this->a = new brs(this);
        this->a->m_a(0, 0)->m_a(-6.0f, 10.0f, -8.0f, 12, 12, 16);
        this->a->m_a(0, 28)->m_a(-8.0f, 10.0f, -6.0f, 2, 12, 12);
        this->a->m_a(0, 28)->m_a(6.0f, 10.0f, -6.0f, 2, 12, 12, true);
        this->a->m_a(16, 40)->m_a(-6.0f, 8.0f, -6.0f, 12, 2, 12);
        this->a->m_a(16, 40)->m_a(-6.0f, 22.0f, -6.0f, 12, 2, 12);
        for (int i2 = 0; i2 < 12; ++i2) {
            this->c[i2] = new brs(this, 0, 0);
            this->c[i2]->m_a(-1.0f, -4.5f, -1.0f, 2, 9, 2);
            this->a->m_a(this->c[i2]);
        }
        this->b = new brs(this, 8, 0);
        this->b->m_a(-1.0f, 15.0f, 0.0f, 2, 2, 1);
        this->a->m_a(this->b);

        this->d[0] = new brs(this, 40, 0);
        this->d[0]->m_a(-2.0f, 14.0f, 7.0f, 4, 4, 8);
        this->d[1] = new brs(this, 0, 54);
        this->d[1]->m_a(0.0f, 14.0f, 0.0f, 3, 3, 7);
        this->d[2] = new brs(this);
        this->d[2]->m_a(41, 32)->m_a(0.0f, 14.0f, 0.0f, 2, 2, 6);
        this->d[2]->m_a(25, 19)->m_a(1.0f, 10.5f, 3.0f, 1, 9, 9);
        this->a->m_a(this->d[0]);
        this->d[0]->m_a(this->d[1]);
        this->d[1]->m_a(this->d[2]);
    }

    void m_a(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        this->m_a(f2, f3, f4, f5, f6, f7, vg2);
        this->a->m_a(f7);
    }

    void m_a(float f2, float f3, float f4, float f5, float f6, float f7, Entity* vg2) {
        JavaMob* ada2 = ((JavaMob*)vg2);
        float f8 = f4 - (float)ada2->tickCount;
        this->a->g = f5 * (3.14159265f / 180);
        this->a->f = f6 * (3.14159265f / 180);
        static const float fArray[] = {1.75f, 0.25f, 0.0f, 0.0f, 0.5f, 0.5f, 0.5f, 0.5f, 1.25f, 0.75f, 0.0f, 0.0f};
        static const float fArray2[] = {0.0f, 0.0f, 0.0f, 0.0f, 0.25f, 1.75f, 1.25f, 0.75f, 0.0f, 0.0f, 0.0f, 0.0f};
        static const float fArray3[] = {0.0f, 0.0f, 0.25f, 1.75f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.75f, 1.25f};
        static const float fArray4[] = {0.0f, 0.0f, 8.0f, -8.0f, -8.0f, 8.0f, 8.0f, -8.0f, 0.0f, 0.0f, 8.0f, -8.0f};
        static const float fArray5[] = {-8.0f, -8.0f, -8.0f, -8.0f, 0.0f, 0.0f, 0.0f, 0.0f, 8.0f, 8.0f, 8.0f, 8.0f};
        static const float fArray6[] = {8.0f, -8.0f, 0.0f, 0.0f, -8.0f, -8.0f, 8.0f, 8.0f, 8.0f, -8.0f, 0.0f, 0.0f};
        float f9 = (1.0f - ada2->spikes(f8)) * 0.55f;
        for (int i2 = 0; i2 < 12; ++i2) {
            this->c[i2]->f = 3.14159265f * fArray[i2];
            this->c[i2]->g = 3.14159265f * fArray2[i2];
            this->c[i2]->h = 3.14159265f * fArray3[i2];
            this->c[i2]->c = fArray4[i2] * (1.0f + rk::m_b(f4 * 1.5f + (float)i2) * 0.01f - f9);
            this->c[i2]->d = 16.0f + fArray5[i2] * (1.0f + rk::m_b(f4 * 1.5f + (float)i2) * 0.01f - f9);
            this->c[i2]->e = fArray6[i2] * (1.0f + rk::m_b(f4 * 1.5f + (float)i2) * 0.01f - f9);
        }
        this->b->e = -8.25f;
        this->b->d = 0; this->b->c = rk::m_a((float)ada2->yRot * 0.3f) * 1.4f;
        this->b->j = true;
        float f10 = ada2->tail(f8);
        this->d[0]->g = rk::m_a(f10) * 3.14159265f * 0.05f;
        this->d[1]->g = rk::m_a(f10) * 3.14159265f * 0.1f;
        this->d[1]->c = -1.5f;
        this->d[1]->d = 0.5f;
        this->d[1]->e = 14.0f;
        this->d[2]->g = rk::m_a(f10) * 3.14159265f * 0.15f;
        this->d[2]->c = 0.5f;
        this->d[2]->d = 0.5f;
        this->d[2]->e = 6.0f;
    }

};

class bqk: public bqm
{ // PolarBear
public:
    using bqm::m_a; using bqm::m_b;

    bqk(): bqm(12, 0.0f) {
        this->s = 128;
        this->t = 64;
        this->a = new brs(this, 0, 0);
        this->a->m_a(-3.5f, -3.0f, -3.0f, 7, 7, 7, 0.0f);
        this->a->m_a(0.0f, 10.0f, -16.0f);
        this->a->m_a(0, 44)->m_a(-2.5f, 1.0f, -6.0f, 5, 3, 3, 0.0f);
        this->a->m_a(26, 0)->m_a(-4.5f, -4.0f, -1.0f, 2, 2, 1, 0.0f);
        brs* brs2 = this->a->m_a(26, 0);
        brs2->i = true;
        brs2->m_a(2.5f, -4.0f, -1.0f, 2, 2, 1, 0.0f);
        this->b = new brs(this);
        this->b->m_a(0, 19)->m_a(-5.0f, -13.0f, -7.0f, 14, 14, 11, 0.0f);
        this->b->m_a(39, 0)->m_a(-4.0f, -25.0f, -7.0f, 12, 12, 10, 0.0f);
        this->b->m_a(-2.0f, 9.0f, 12.0f);
        int n2 = 10;
        this->c = new brs(this, 50, 22);
        this->c->m_a(-2.0f, 0.0f, -2.0f, 4, 10, 8, 0.0f);
        this->c->m_a(-3.5f, 14.0f, 6.0f);
        this->d = new brs(this, 50, 22);
        this->d->m_a(-2.0f, 0.0f, -2.0f, 4, 10, 8, 0.0f);
        this->d->m_a(3.5f, 14.0f, 6.0f);
        this->e = new brs(this, 50, 40);
        this->e->m_a(-2.0f, 0.0f, -2.0f, 4, 10, 6, 0.0f);
        this->e->m_a(-2.5f, 14.0f, -7.0f);
        this->f = new brs(this, 50, 40);
        this->f->m_a(-2.0f, 0.0f, -2.0f, 4, 10, 6, 0.0f);
        this->f->m_a(2.5f, 14.0f, -7.0f);
        this->c->c -= 1.0f;
        this->d->c += 1.0f;
        this->c->e += 0.0f;
        this->d->e += 0.0f;
        this->e->c -= 1.0f;
        this->f->c += 1.0f;
        this->e->e -= 1.0f;
        this->f->e -= 1.0f;
        this->h += 2.0f;
    }

    void m_a(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        this->m_a(f2, f3, f4, f5, f6, f7, vg2);
        if (this->q) {
            float f8 = 2.0f;
            this->g = 16.0f;
            this->h = 4.0f;
            bus::m_G();
            bus::m_b(0.6666667f, 0.6666667f, 0.6666667f);
            bus::m_c(0.0f, this->g * f7, this->h * f7);
            this->a->m_a(f7);
            bus::m_H();
            bus::m_G();
            bus::m_b(0.5f, 0.5f, 0.5f);
            bus::m_c(0.0f, 24.0f * f7, 0.0f);
            this->b->m_a(f7);
            this->c->m_a(f7);
            this->d->m_a(f7);
            this->e->m_a(f7);
            this->f->m_a(f7);
            bus::m_H();
        } else {
            this->a->m_a(f7);
            this->b->m_a(f7);
            this->c->m_a(f7);
            this->d->m_a(f7);
            this->e->m_a(f7);
            this->f->m_a(f7);
        }
    }

    void m_a(float f2, float f3, float f4, float f5, float f6, float f7, Entity* vg2) {
        bqm::m_a(f2, f3, f4, f5, f6, f7, vg2);
        float f8 = f4 - (float)vg2->tickCount;
        float f9 = (((JavaMob*)vg2))->rearing(f8);
        f9 *= f9;
        float f10 = 1.0f - f9;
        this->b->f = 1.5707964f - f9 * 3.14159265f * 0.35f;
        this->b->d = 9.0f * f10 + 11.0f * f9;
        this->e->d = 14.0f * f10 + -6.0f * f9;
        this->e->e = -8.0f * f10 + -4.0f * f9;
        this->e->f -= f9 * 3.14159265f * 0.45f;
        this->f->d = this->e->d;
        this->f->e = this->e->e;
        this->f->f -= f9 * 3.14159265f * 0.45f;
        this->a->d = 10.0f * f10 + -12.0f * f9;
        this->a->e = -16.0f * f10 + -3.0f * f9;
        this->a->f += f9 * 3.14159265f * 0.15f;
    }

};

class bqh: public bqf
{ // Parrot
public:
    using bqf::m_a; using bqf::m_b;

    brs* a;
    brs* b;
    brs* c;
    brs* d;
    brs* e;
    brs* f;
    brs* g;
    brs* h;
    brs* i;
    brs* j;
    brs* k;
    int l;

    bqh() {
        this->l = 1;
        this->s = 32;
        this->t = 32;
        this->a = new brs(this, 2, 8);
        this->a->m_a(-1.5f, 0.0f, -1.5f, 3, 6, 3);
        this->a->m_a(0.0f, 16.5f, -3.0f);
        this->b = new brs(this, 22, 1);
        this->b->m_a(-1.5f, -1.0f, -1.0f, 3, 4, 1);
        this->b->m_a(0.0f, 21.07f, 1.16f);
        this->c = new brs(this, 19, 8);
        this->c->m_a(-0.5f, 0.0f, -1.5f, 1, 5, 3);
        this->c->m_a(1.5f, 16.94f, -2.76f);
        this->d = new brs(this, 19, 8);
        this->d->m_a(-0.5f, 0.0f, -1.5f, 1, 5, 3);
        this->d->m_a(-1.5f, 16.94f, -2.76f);
        this->e = new brs(this, 2, 2);
        this->e->m_a(-1.0f, -1.5f, -1.0f, 2, 3, 2);
        this->e->m_a(0.0f, 15.69f, -2.76f);
        this->f = new brs(this, 10, 0);
        this->f->m_a(-1.0f, -0.5f, -2.0f, 2, 1, 4);
        this->f->m_a(0.0f, -2.0f, -1.0f);
        this->e->m_a(this->f);
        this->g = new brs(this, 11, 7);
        this->g->m_a(-0.5f, -1.0f, -0.5f, 1, 2, 1);
        this->g->m_a(0.0f, -0.5f, -1.5f);
        this->e->m_a(this->g);
        this->h = new brs(this, 16, 7);
        this->h->m_a(-0.5f, 0.0f, -0.5f, 1, 2, 1);
        this->h->m_a(0.0f, -1.75f, -2.45f);
        this->e->m_a(this->h);
        this->i = new brs(this, 2, 18);
        this->i->m_a(0.0f, -4.0f, -2.0f, 0, 5, 4);
        this->i->m_a(0.0f, -2.15f, 0.15f);
        this->e->m_a(this->i);
        this->j = new brs(this, 14, 18);
        this->j->m_a(-0.5f, 0.0f, -0.5f, 1, 2, 1);
        this->j->m_a(1.0f, 22.0f, -1.05f);
        this->k = new brs(this, 14, 18);
        this->k->m_a(-0.5f, 0.0f, -0.5f, 1, 2, 1);
        this->k->m_a(-1.0f, 22.0f, -1.05f);
    }

    void m_a(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        this->a->m_a(f7);
        this->c->m_a(f7);
        this->d->m_a(f7);
        this->b->m_a(f7);
        this->e->m_a(f7);
        this->j->m_a(f7);
        this->k->m_a(f7);
    }

    void m_a(float f2, float f3, float f4, float f5, float f6, float f7, Entity* vg2) {
        float f8 = f4 * 0.3f;
        this->e->f = f6 * (3.14159265f / 180);
        this->e->g = f5 * (3.14159265f / 180);
        this->e->h = 0.0f;
        this->e->c = 0.0f;
        this->a->c = 0.0f;
        this->b->c = 0.0f;
        this->d->c = -1.5f;
        this->c->c = 1.5f;
        if (this->l != 0) {
            if (this->l == 2) {
                return;
            }
            if (this->l == 3) {
                float f9 = rk::m_b((float)vg2->tickCount);
                float f10 = rk::m_a((float)vg2->tickCount);
                this->e->c = f9;
                this->e->d = 15.69f + f10;
                this->e->f = 0.0f;
                this->e->g = 0.0f;
                this->e->h = rk::m_a((float)vg2->tickCount) * 0.4f;
                this->a->c = f9;
                this->a->d = 16.5f + f10;
                this->c->h = -0.0873f - f4;
                this->c->c = 1.5f + f9;
                this->c->d = 16.94f + f10;
                this->d->h = 0.0873f + f4;
                this->d->c = -1.5f + f9;
                this->d->d = 16.94f + f10;
                this->b->c = f9;
                this->b->d = 21.07f + f10;
                return;
            }
            this->j->f += rk::m_b(f2 * 0.6662f) * 1.4f * f3;
            this->k->f += rk::m_b(f2 * 0.6662f + 3.14159265f) * 1.4f * f3;
        }
        this->e->d = 15.69f + f8;
        this->b->f = 1.015f + rk::m_b(f2 * 0.6662f) * 0.3f * f3;
        this->b->d = 21.07f + f8;
        this->a->d = 16.5f + f8;
        this->c->h = -0.0873f - f4;
        this->c->d = 16.94f + f8;
        this->d->h = 0.0873f + f4;
        this->d->d = 16.94f + f8;
        this->j->d = 22.0f + f8;
        this->k->d = 22.0f + f8;
    }

    void m_a(JavaMob* vp2, float f2, float f3, float f4) {
        this->i->f = -0.2214f;
        this->a->f = 0.4937f;
        this->c->f = -0.6981f;
        this->c->g = (float)(-3.14159265);
        this->d->f = -0.6981f;
        this->d->g = (float)(-3.14159265);
        this->j->f = -0.0299f;
        this->k->f = -0.0299f;
        this->j->d = 22.0f;
        this->k->d = 22.0f;
        if (true) {
            JavaMob* aac2 = ((JavaMob*)vp2);
            if (aac2->dancing()) {
                this->j->h = -0.34906584f;
                this->k->h = 0.34906584f;
                this->l = 3;
                return;
            }
            if (aac2->sitting()) {
                float f5 = 1.9f;
                this->e->d = 17.59f;
                this->b->f = 1.5388988f;
                this->b->d = 22.97f;
                this->a->d = 18.4f;
                this->c->h = -0.0873f;
                this->c->d = 18.84f;
                this->d->h = 0.0873f;
                this->d->d = 18.84f;
                this->j->d += 1.9f;
                this->k->d += 1.9f;
                this->j->f += 1.5707964f;
                this->k->f += 1.5707964f;
                this->l = 2;
            } else if (aac2->flying()) {
                this->j->f += 0.6981317f;
                this->k->f += 0.6981317f;
                this->l = 0;
            } else {
                this->l = 1;
            }
            this->j->h = 0.0f;
            this->k->h = 0.0f;
        }
    }

};

class bpy: public bqf
{ // Illager
public:
    using bqf::m_a; using bqf::m_b;

    brs* a;
    brs* b;
    brs* c;
    brs* d;
    brs* e;
    brs* f;
    brs* g;
    brs* h;
    brs* i;

    bpy(float f2, float f3, int n2, int n3) {
        this->a = (new brs(this))->m_b(n2, n3);
        this->a->m_a(0.0f, 0.0f + f3, 0.0f);
        this->a->m_a(0, 0)->m_a(-4.0f, -10.0f, -4.0f, 8, 10, 8, f2);
        this->b = (new brs(this, 32, 0))->m_b(n2, n3);
        this->b->m_a(-4.0f, -10.0f, -4.0f, 8, 12, 8, f2 + 0.45f);
        this->a->m_a(this->b);
        this->b->j = false;
        this->g = (new brs(this))->m_b(n2, n3);
        this->g->m_a(0.0f, f3 - 2.0f, 0.0f);
        this->g->m_a(24, 0)->m_a(-1.0f, -1.0f, -6.0f, 2, 4, 2, f2);
        this->a->m_a(this->g);
        this->c = (new brs(this))->m_b(n2, n3);
        this->c->m_a(0.0f, 0.0f + f3, 0.0f);
        this->c->m_a(16, 20)->m_a(-4.0f, 0.0f, -3.0f, 8, 12, 6, f2);
        this->c->m_a(0, 38)->m_a(-4.0f, 0.0f, -3.0f, 8, 18, 6, f2 + 0.5f);
        this->d = (new brs(this))->m_b(n2, n3);
        this->d->m_a(0.0f, 0.0f + f3 + 2.0f, 0.0f);
        this->d->m_a(44, 22)->m_a(-8.0f, -2.0f, -2.0f, 4, 8, 4, f2);
        brs* brs2 = (new brs(this, 44, 22))->m_b(n2, n3);
        brs2->i = true;
        brs2->m_a(4.0f, -2.0f, -2.0f, 4, 8, 4, f2);
        this->d->m_a(brs2);
        this->d->m_a(40, 38)->m_a(-4.0f, 2.0f, -2.0f, 8, 4, 4, f2);
        this->e = (new brs(this, 0, 22))->m_b(n2, n3);
        this->e->m_a(-2.0f, 12.0f + f3, 0.0f);
        this->e->m_a(-2.0f, 0.0f, -2.0f, 4, 12, 4, f2);
        this->f = (new brs(this, 0, 22))->m_b(n2, n3);
        this->f->i = true;
        this->f->m_a(2.0f, 12.0f + f3, 0.0f);
        this->f->m_a(-2.0f, 0.0f, -2.0f, 4, 12, 4, f2);
        this->h = (new brs(this, 40, 46))->m_b(n2, n3);
        this->h->m_a(-3.0f, -2.0f, -2.0f, 4, 12, 4, f2);
        this->h->m_a(-5.0f, 2.0f + f3, 0.0f);
        this->i = (new brs(this, 40, 46))->m_b(n2, n3);
        this->i->i = true;
        this->i->m_a(-1.0f, -2.0f, -2.0f, 4, 12, 4, f2);
        this->i->m_a(5.0f, 2.0f + f3, 0.0f);
    }

    void m_a(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        this->m_a(f2, f3, f4, f5, f6, f7, vg2);
        this->a->m_a(f7);
        this->c->m_a(f7);
        this->e->m_a(f7);
        this->f->m_a(f7);
        JavaMob* aco2 = ((JavaMob*)vg2);
        if (aco2->pose() == 0) {
            this->d->m_a(f7);
        } else {
            this->h->m_a(f7);
            this->i->m_a(f7);
        }
    }

    void m_a(float f2, float f3, float f4, float f5, float f6, float f7, Entity* vg2) {
        this->a->g = f5 * (3.14159265f / 180);
        this->a->f = f6 * (3.14159265f / 180);
        this->d->d = 3.0f;
        this->d->e = -1.0f;
        this->d->f = -0.75f;
        this->e->f = rk::m_b(f2 * 0.6662f) * 1.4f * f3 * 0.5f;
        this->f->f = rk::m_b(f2 * 0.6662f + 3.14159265f) * 1.4f * f3 * 0.5f;
        this->e->g = 0.0f;
        this->f->g = 0.0f;
        int a2 = (((JavaMob*)vg2))->pose();
        if (a2 == 1) {
            float f8 = rk::m_a(this->o * 3.14159265f);
            float f9 = rk::m_a((1.0f - (1.0f - this->o) * (1.0f - this->o)) * 3.14159265f);
            this->h->h = 0.0f;
            this->i->h = 0.0f;
            this->h->g = 0.15707964f;
            this->i->g = -0.15707964f;
            if ((((JavaMob*)vg2))->pose() >= 0) {
                this->h->f = -1.8849558f + rk::m_b(f4 * 0.09f) * 0.15f;
                this->i->f = -0.0f + rk::m_b(f4 * 0.19f) * 0.5f;
                this->h->f += f8 * 2.2f - f9 * 0.4f;
                this->i->f += f8 * 1.2f - f9 * 0.4f;
            } else {
                this->h->f = -0.0f + rk::m_b(f4 * 0.19f) * 0.5f;
                this->i->f = -1.8849558f + rk::m_b(f4 * 0.09f) * 0.15f;
                this->h->f += f8 * 1.2f - f9 * 0.4f;
                this->i->f += f8 * 2.2f - f9 * 0.4f;
            }
            this->h->h += rk::m_b(f4 * 0.09f) * 0.05f + 0.05f;
            this->i->h -= rk::m_b(f4 * 0.09f) * 0.05f + 0.05f;
            this->h->f += rk::m_a(f4 * 0.067f) * 0.05f;
            this->i->f -= rk::m_a(f4 * 0.067f) * 0.05f;
        } else if (a2 == 2) {
            this->h->e = 0.0f;
            this->h->c = -5.0f;
            this->i->e = 0.0f;
            this->i->c = 5.0f;
            this->h->f = rk::m_b(f4 * 0.6662f) * 0.25f;
            this->i->f = rk::m_b(f4 * 0.6662f) * 0.25f;
            this->h->h = 2.3561945f;
            this->i->h = -2.3561945f;
            this->h->g = 0.0f;
            this->i->g = 0.0f;
        } else if (a2 == 3) {
            this->h->g = -0.1f + this->a->g;
            this->h->f = -1.5707964f + this->a->f;
            this->i->f = -0.9424779f + this->a->f;
            this->i->g = this->a->g - 0.4f;
            this->i->h = 1.5707964f;
        }
    }

};

class bre: public bpx
{ // Vex
public:
    using bpx::m_a; using bpx::m_b;

    brs* a;
    brs* b;

    bre(): bre(0.0f) {
    }

    bre(float f2): bpx(f2, 0.0f, 64, 64) {
        this->k->j = false;
        this->f->j = false;
        this->j = new brs(this, 32, 0);
        this->j->m_a(-1.0f, -1.0f, -2.0f, 6, 10, 4, 0.0f);
        this->j->m_a(-1.9f, 12.0f, 0.0f);
        this->b = new brs(this, 0, 32);
        this->b->m_a(-20.0f, 0.0f, 0.0f, 20, 12, 1);
        this->a = new brs(this, 0, 32);
        this->a->i = true;
        this->a->m_a(0.0f, 0.0f, 0.0f, 20, 12, 1);
    }

    void m_a(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        bpx::m_a(vg2, f2, f3, f4, f5, f6, f7);
        this->b->m_a(f7);
        this->a->m_a(f7);
    }

    void m_a(float f2, float f3, float f4, float f5, float f6, float f7, Entity* vg2) {
        bpx::m_a(f2, f3, f4, f5, f6, f7, vg2);
        JavaMob* adp2 = ((JavaMob*)vg2);
        if (adp2->angry()) {
            if (adp2->pose() >= 0) {
                this->h->f = 3.7699115f;
            } else {
                this->i->f = 3.7699115f;
            }
        }
        this->j->f += 0.62831855f;
        this->b->e = 2.0f;
        this->a->e = 2.0f;
        this->b->d = 1.0f;
        this->a->d = 1.0f;
        this->b->g = 0.47123894f + rk::m_b(f4 * 0.8f) * 3.14159265f * 0.05f;
        this->a->g = -this->b->g;
        this->a->h = -0.47123894f;
        this->a->f = 0.47123894f;
        this->b->f = 0.47123894f;
        this->b->h = 0.47123894f;
    }

    int m_a() {
        return 23;
    }

};

class bqs: public bqf
{ // Shulker
public:
    using bqf::m_a; using bqf::m_b;

    brs* a;
    brs* b;
    brs* c;

    bqs() {
        this->t = 64;
        this->s = 64;
        this->b = new brs(this);
        this->a = new brs(this);
        this->c = new brs(this);
        this->b->m_a(0, 0)->m_a(-8.0f, -16.0f, -8.0f, 16, 12, 16);
        this->b->m_a(0.0f, 24.0f, 0.0f);
        this->a->m_a(0, 28)->m_a(-8.0f, -8.0f, -8.0f, 16, 8, 16);
        this->a->m_a(0.0f, 24.0f, 0.0f);
        this->c->m_a(0, 52)->m_a(-3.0f, 0.0f, -3.0f, 6, 6, 6);
        this->c->m_a(0.0f, 12.0f, 0.0f);
    }

    void m_a(float f2, float f3, float f4, float f5, float f6, float f7, Entity* vg2) {
        JavaMob* adi2 = ((JavaMob*)vg2);
        float f8 = f4 - (float)adi2->tickCount;
        float f9 = (0.5f + adi2->peek(f8)) * 3.14159265f;
        float f10 = -1.0f + rk::m_a(f9);
        float f11 = 0.0f;
        if (f9 > 3.14159265f) {
            f11 = rk::m_a(f4 * 0.1f) * 0.7f;
        }
        this->b->m_a(0.0f, 16.0f + rk::m_a(f9) * 8.0f + f11, 0.0f);
        this->b->g = adi2->peek(f8) > 0.3f ? f10 * f10 * f10 * f10 * 3.14159265f * 0.125f : 0.0f;
        this->c->f = f6 * (3.14159265f / 180);
        this->c->g = f5 * (3.14159265f / 180);
    }

    void m_a(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        this->a->m_a(f7);
        this->b->m_a(f7);
    }

};

class brj: public bqf
{ // Wither
public:
    using bqf::m_a; using bqf::m_b;

    brs* a[24] = {};
    brs* b[24] = {};

    brj(float f2) {
        this->s = 64;
        this->t = 64;

        this->a[0] = new brs(this, 0, 16);
        this->a[0]->m_a(-10.0f, 3.9f, -0.5f, 20, 3, 3, f2);
        this->a[1] = (new brs(this))->m_b(this->s, this->t);
        this->a[1]->m_a(-2.0f, 6.9f, -0.5f);
        this->a[1]->m_a(0, 22)->m_a(0.0f, 0.0f, 0.0f, 3, 10, 3, f2);
        this->a[1]->m_a(24, 22)->m_a(-4.0f, 1.5f, 0.5f, 11, 2, 2, f2);
        this->a[1]->m_a(24, 22)->m_a(-4.0f, 4.0f, 0.5f, 11, 2, 2, f2);
        this->a[1]->m_a(24, 22)->m_a(-4.0f, 6.5f, 0.5f, 11, 2, 2, f2);
        this->a[2] = new brs(this, 12, 22);
        this->a[2]->m_a(0.0f, 0.0f, 0.0f, 3, 6, 3, f2);

        this->b[0] = new brs(this, 0, 0);
        this->b[0]->m_a(-4.0f, -4.0f, -4.0f, 8, 8, 8, f2);
        this->b[1] = new brs(this, 32, 0);
        this->b[1]->m_a(-4.0f, -4.0f, -4.0f, 6, 6, 6, f2);
        this->b[1]->c = -8.0f;
        this->b[1]->d = 4.0f;
        this->b[2] = new brs(this, 32, 0);
        this->b[2]->m_a(-4.0f, -4.0f, -4.0f, 6, 6, 6, f2);
        this->b[2]->c = 10.0f;
        this->b[2]->d = 4.0f;
    }

    void m_a(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        this->m_a(f2, f3, f4, f5, f6, f7, vg2);
        for (int bi = 0; bi < (int)(sizeof(this->b) / sizeof(this->b[0])) && this->b[bi]; ++bi) { brs* brs2 = this->b[bi];
            brs2->m_a(f7);
        }
        for (int bi = 0; bi < (int)(sizeof(this->a) / sizeof(this->a[0])) && this->a[bi]; ++bi) { brs* brs2 = this->a[bi];
            brs2->m_a(f7);
        }
    }

    void m_a(float f2, float f3, float f4, float f5, float f6, float f7, Entity* vg2) {
        float f8 = rk::m_b(f4 * 0.1f);
        this->a[1]->f = (0.065f + 0.05f * f8) * 3.14159265f;
        this->a[2]->m_a(-2.0f, 6.9f + rk::m_b(this->a[1]->f) * 10.0f, -0.5f + rk::m_a(this->a[1]->f) * 10.0f);
        this->a[2]->f = (0.265f + 0.1f * f8) * 3.14159265f;
        this->b[0]->g = f5 * (3.14159265f / 180);
        this->b[0]->f = f6 * (3.14159265f / 180);
    }

    void m_a(JavaMob* vp2, float f2, float f3, float f4) {
        JavaMob* abx2 = ((JavaMob*)vp2);
        for (int i2 = 1; i2 < 3; ++i2) {
            this->b[i2]->g = (abx2->headYaw(i2 - 1) - vp2->yBodyRot) * (3.14159265f / 180);
            this->b[i2]->f = abx2->headPitch(i2 - 1) * (3.14159265f / 180);
        }
    }

};

class brh: public bpx
{ // ZombieVillager
public:
    using bpx::m_a; using bpx::m_b;

    brh(): brh(0.0f, 0.0f, false) {
    }

    brh(float f2, float f3, bool bl2): bpx(f2, 0.0f, 64, bl2 ? 32 : 64) {
        if (bl2) {
            this->e = new brs(this, 0, 0);
            this->e->m_a(-4.0f, -10.0f, -4.0f, 8, 8, 8, f2);
            this->e->m_a(0.0f, 0.0f + f3, 0.0f);
            this->g = new brs(this, 16, 16);
            this->g->m_a(0.0f, 0.0f + f3, 0.0f);
            this->g->m_a(-4.0f, 0.0f, -2.0f, 8, 12, 4, f2 + 0.1f);
            this->j = new brs(this, 0, 16);
            this->j->m_a(-2.0f, 12.0f + f3, 0.0f);
            this->j->m_a(-2.0f, 0.0f, -2.0f, 4, 12, 4, f2 + 0.1f);
            this->k = new brs(this, 0, 16);
            this->k->i = true;
            this->k->m_a(2.0f, 12.0f + f3, 0.0f);
            this->k->m_a(-2.0f, 0.0f, -2.0f, 4, 12, 4, f2 + 0.1f);
        } else {
            this->e = new brs(this, 0, 0);
            this->e->m_a(0.0f, f3, 0.0f);
            this->e->m_a(0, 0)->m_a(-4.0f, -10.0f, -4.0f, 8, 10, 8, f2);
            this->e->m_a(24, 0)->m_a(-1.0f, -3.0f, -6.0f, 2, 4, 2, f2);
            this->g = new brs(this, 16, 20);
            this->g->m_a(0.0f, 0.0f + f3, 0.0f);
            this->g->m_a(-4.0f, 0.0f, -3.0f, 8, 12, 6, f2);
            this->g->m_a(0, 38)->m_a(-4.0f, 0.0f, -3.0f, 8, 18, 6, f2 + 0.05f);
            this->h = new brs(this, 44, 38);
            this->h->m_a(-3.0f, -2.0f, -2.0f, 4, 12, 4, f2);
            this->h->m_a(-5.0f, 2.0f + f3, 0.0f);
            this->i = new brs(this, 44, 38);
            this->i->i = true;
            this->i->m_a(-1.0f, -2.0f, -2.0f, 4, 12, 4, f2);
            this->i->m_a(5.0f, 2.0f + f3, 0.0f);
            this->j = new brs(this, 0, 22);
            this->j->m_a(-2.0f, 12.0f + f3, 0.0f);
            this->j->m_a(-2.0f, 0.0f, -2.0f, 4, 12, 4, f2);
            this->k = new brs(this, 0, 22);
            this->k->i = true;
            this->k->m_a(2.0f, 12.0f + f3, 0.0f);
            this->k->m_a(-2.0f, 0.0f, -2.0f, 4, 12, 4, f2);
        }
    }

    void m_a(float f2, float f3, float f4, float f5, float f6, float f7, Entity* vg2) {
        float f8;
        bpx::m_a(f2, f3, f4, f5, f6, f7, vg2);
        JavaMob* adt2 = ((JavaMob*)vg2);
        float f9 = rk::m_a(this->o * 3.14159265f);
        float f10 = rk::m_a((1.0f - (1.0f - this->o) * (1.0f - this->o)) * 3.14159265f);
        this->h->h = 0.0f;
        this->i->h = 0.0f;
        this->h->g = -(0.1f - f9 * 0.6f);
        this->i->g = 0.1f - f9 * 0.6f;
        this->h->f = f8 = (float)(-3.14159265) / (adt2->angry() ? 1.5f : 2.25f);
        this->i->f = f8;
        this->h->f += f9 * 1.2f - f10 * 0.4f;
        this->i->f += f9 * 1.2f - f10 * 0.4f;
        this->h->h += rk::m_b(f4 * 0.09f) * 0.05f + 0.05f;
        this->i->h -= rk::m_b(f4 * 0.09f) * 0.05f + 0.05f;
        this->h->f += rk::m_a(f4 * 0.067f) * 0.05f;
        this->i->f -= rk::m_a(f4 * 0.067f) * 0.05f;
    }

};

class bpj: public bqf
{ // Boat
public:
    using bqf::m_a; using bqf::m_b;

    brs* a[5] = {};
    brs* b[2] = {};
    brs* c;
    int d;

    bpj() {
        this->d = 0;
        this->a[0] = (new brs(this, 0, 0))->m_b(128, 64);
        this->a[1] = (new brs(this, 0, 19))->m_b(128, 64);
        this->a[2] = (new brs(this, 0, 27))->m_b(128, 64);
        this->a[3] = (new brs(this, 0, 35))->m_b(128, 64);
        this->a[4] = (new brs(this, 0, 43))->m_b(128, 64);
        int n2 = 32;
        int n3 = 6;
        int n4 = 20;
        int n5 = 4;
        int n6 = 28;
        this->a[0]->m_a(-14.0f, -9.0f, -3.0f, 28, 16, 3, 0.0f);
        this->a[0]->m_a(0.0f, 3.0f, 1.0f);
        this->a[1]->m_a(-13.0f, -7.0f, -1.0f, 18, 6, 2, 0.0f);
        this->a[1]->m_a(-15.0f, 4.0f, 4.0f);
        this->a[2]->m_a(-8.0f, -7.0f, -1.0f, 16, 6, 2, 0.0f);
        this->a[2]->m_a(15.0f, 4.0f, 0.0f);
        this->a[3]->m_a(-14.0f, -7.0f, -1.0f, 28, 6, 2, 0.0f);
        this->a[3]->m_a(0.0f, 4.0f, -9.0f);
        this->a[4]->m_a(-14.0f, -7.0f, -1.0f, 28, 6, 2, 0.0f);
        this->a[4]->m_a(0.0f, 4.0f, 9.0f);
        this->a[0]->f = 1.5707964f;
        this->a[1]->g = 4.712389f;
        this->a[2]->g = 1.5707964f;
        this->a[3]->g = 3.14159265f;
        this->b[0] = this->m_a(true);
        this->b[0]->m_a(3.0f, -5.0f, 9.0f);
        this->b[1] = this->m_a(false);
        this->b[1]->m_a(3.0f, -5.0f, -9.0f);
        this->b[1]->g = 3.14159265f;
        this->b[0]->h = 0.19634955f;
        this->b[1]->h = 0.19634955f;
        this->c = (new brs(this, 0, 0))->m_b(128, 64);
        this->c->m_a(-14.0f, -9.0f, -3.0f, 28, 16, 3, 0.0f);
        this->c->m_a(0.0f, -3.0f, 1.0f);
        this->c->f = 1.5707964f;
    }

    void m_a(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        bus::m_b(90.0f, 0.0f, 1.0f, 0.0f);
        Boat* afd2 = (Boat*)vg2;
        this->m_a(f2, f3, f4, f5, f6, f7, vg2);
        for (int i2 = 0; i2 < 5; ++i2) {
            this->a[i2]->m_a(f7);
        }
        this->m_a(afd2, 0, f7, f2);
        this->m_a(afd2, 1, f7, f2);
    }

    void m_b(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        bus::m_b(90.0f, 0.0f, 1.0f, 0.0f);
        bus::m_a(false, false, false, false);
        this->c->m_a(f7);
        bus::m_a(true, true, true, true);
    }

    brs* m_a(bool bl2) {
        brs* brs2 = (new brs(this, 62, bl2 ? 0 : 20))->m_b(128, 64);
        int n2 = 20;
        int n3 = 7;
        int n4 = 6;
        float f2 = -5.0f;
        brs2->m_a(-1.0f, 0.0f, -5.0f, 2, 2, 18);
        brs2->m_a(bl2 ? -1.001f : 0.001f, -3.0f, 8.0f, 1, 6, 7);
        return brs2;
    }

    void m_a(Boat* afd2, int n2, float f2, float f3) {
        float f4 = afd2->paddle(n2, f3);
        brs* brs2 = this->b[n2];
        brs2->f = (float)rk::m_b(-1.0471975803375244, -0.2617993950843811, (double)((rk::m_a(-f4) + 1.0f) / 2.0f));
        brs2->g = (float)rk::m_b(-0.7853981852531433, 0.7853981852531433, (double)((rk::m_a(-f4 + 1.0f) + 1.0f) / 2.0f));
        if (n2 == 1) {
            brs2->g = 3.14159265f - brs2->g;
        }
        brs2->m_a(f2);
    }

};

class bqe: public bqf
{ // Minecart
public:
    using bqf::m_a; using bqf::m_b;

    brs* a[7] = {};

    bqe() {
        this->a[0] = new brs(this, 0, 10);
        this->a[1] = new brs(this, 0, 0);
        this->a[2] = new brs(this, 0, 0);
        this->a[3] = new brs(this, 0, 0);
        this->a[4] = new brs(this, 0, 0);
        this->a[5] = new brs(this, 44, 10);
        int n2 = 20;
        int n3 = 8;
        int n4 = 16;
        int n5 = 4;
        this->a[0]->m_a(-10.0f, -8.0f, -1.0f, 20, 16, 2, 0.0f);
        this->a[0]->m_a(0.0f, 4.0f, 0.0f);
        this->a[5]->m_a(-9.0f, -7.0f, -1.0f, 18, 14, 1, 0.0f);
        this->a[5]->m_a(0.0f, 4.0f, 0.0f);
        this->a[1]->m_a(-8.0f, -9.0f, -1.0f, 16, 8, 2, 0.0f);
        this->a[1]->m_a(-9.0f, 4.0f, 0.0f);
        this->a[2]->m_a(-8.0f, -9.0f, -1.0f, 16, 8, 2, 0.0f);
        this->a[2]->m_a(9.0f, 4.0f, 0.0f);
        this->a[3]->m_a(-8.0f, -9.0f, -1.0f, 16, 8, 2, 0.0f);
        this->a[3]->m_a(0.0f, 4.0f, -7.0f);
        this->a[4]->m_a(-8.0f, -9.0f, -1.0f, 16, 8, 2, 0.0f);
        this->a[4]->m_a(0.0f, 4.0f, 7.0f);
        this->a[0]->f = 1.5707964f;
        this->a[1]->g = 4.712389f;
        this->a[2]->g = 1.5707964f;
        this->a[3]->g = 3.14159265f;
        this->a[5]->f = -1.5707964f;
    }

    void m_a(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        this->a[5]->d = 4.0f - f4;
        for (int i2 = 0; i2 < 6; ++i2) {
            this->a[i2]->m_a(f7);
        }
    }

};

class bps: public bqf
{ // EvokerFangs
public:
    using bqf::m_a; using bqf::m_b;

    brs* a;
    brs* b;
    brs* c;

    bps() {
        this->a = new brs(this, 0, 0);
        this->a->m_a(-5.0f, 22.0f, -5.0f);
        this->a->m_a(0.0f, 0.0f, 0.0f, 10, 12, 10);
        this->b = new brs(this, 40, 0);
        this->b->m_a(1.5f, 22.0f, -4.0f);
        this->b->m_a(0.0f, 0.0f, 0.0f, 4, 14, 8);
        this->c = new brs(this, 40, 0);
        this->c->m_a(-1.5f, 22.0f, 4.0f);
        this->c->m_a(0.0f, 0.0f, 0.0f, 4, 14, 8);
    }

    void m_a(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        float f8 = f2 * 2.0f;
        if (f8 > 1.0f) {
            f8 = 1.0f;
        }
        f8 = 1.0f - f8 * f8 * f8;
        this->b->h = 3.14159265f - f8 * 0.35f * 3.14159265f;
        this->c->h = 3.14159265f + f8 * 0.35f * 3.14159265f;
        this->c->g = 3.14159265f;
        float f9 = (f2 + rk::m_a(f2 * 2.7f)) * 0.6f * 12.0f;
        this->c->d = this->b->d = 24.0f - f9;
        this->a->d = this->b->d;
        this->a->m_a(f7);
        this->b->m_a(f7);
        this->c->m_a(f7);
    }

};

class bqr: public bqf
{ // ShulkerBullet
public:
    using bqf::m_a; using bqf::m_b;

    brs* a;

    bqr() {
        this->s = 64;
        this->t = 32;
        this->a = new brs(this);
        this->a->m_a(0, 0)->m_a(-4.0f, -4.0f, -1.0f, 8, 8, 2, 0.0f);
        this->a->m_a(0, 10)->m_a(-1.0f, -4.0f, -4.0f, 2, 8, 8, 0.0f);
        this->a->m_a(20, 0)->m_a(-4.0f, -1.0f, -4.0f, 8, 2, 8, 0.0f);
        this->a->m_a(0.0f, 0.0f, 0.0f);
    }

    void m_a(Entity* vg2, float f2, float f3, float f4, float f5, float f6, float f7) {
        this->m_a(f2, f3, f4, f5, f6, f7, vg2);
        this->a->m_a(f7);
    }

    void m_a(float f2, float f3, float f4, float f5, float f6, float f7, Entity* vg2) {
        bqf::m_a(f2, f3, f4, f5, f6, f7, vg2);
        this->a->g = f5 * (3.14159265f / 180);
        this->a->f = f6 * (3.14159265f / 180);
    }

};

class bqt: public bqf
{ // Skull
public:
    using bqf::m_a; using bqf::m_b;

    brs* a;
    brs* b;

    bqt() {
        this->a = new brs(this, 0, 0);
        this->a->m_a(-12.0f, -14.0f, -1.0f, 24, 12, 2, 0.0f);
        this->b = new brs(this, 0, 14);
        this->b->m_a(-1.0f, -2.0f, -1.0f, 2, 14, 2, 0.0f);
    }

    void m_a() {
        this->a->m_a(0.0625f);
        this->b->m_a(0.0625f);
    }

};

#endif

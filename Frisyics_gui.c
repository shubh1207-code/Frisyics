/*
 * Frisyics — GUI version (Win32 API, no external libraries)
 * Physics playground for games & animations.
 * Choose object state (solid / air / water / jelly), set dimensions,
 * then export as Blender / Python / JavaScript animation.
 *
 * Build:  gcc Frisyics_gui.c -lm -lgdi32 -luser32 -lcomdlg32 -lcomctl32 -lole32 -O2 -mwindows -o Frisyics_gui.exe
 */

#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <direct.h>

/* ---------- simulation constants ---------- */

#define FRAMES     240
#define DT         (1.0 / 60.0)
#define G          9.81
#define MAXP       24
#define GROUND_Y   0.0
#define FPS        60

static double fx[FRAMES][MAXP], fy[FRAMES][MAXP], fz[FRAMES][MAXP];
static int    fcount = 1;
static char   stateName[32] = "solid";
static int    stateId = 0;

static double objRadius = 0.5;
static int    shapeIsBox = 0;
static double boxW = 12.0;        /* width  (X) of the animation boundary box */
static double boxD = 10.0;        /* depth  (Y) of the animation boundary box */
static double boxH = 10.0;        /* height (Z) of the animation boundary box */
static double objMass = 1.0;      /* kg; 0.1 to 10 */
static double fluidDensity = 1.0; /* density for Air (gas) and Water      */

typedef struct {
    double restitution;
    double wallBounce;
    double buoyancy;
    double stiffness;
    double damping;
    double cohesion;
    int    particles;
} Preset;

static Preset presetFor(int state)
{
    Preset p = {0};
    switch (state) {
        case 1: p.restitution = 0.80; p.wallBounce = 0.60; p.particles = 1; break;
        case 2: p.restitution = 0.15; p.wallBounce = 0.50;
                p.buoyancy = 1.20;    p.particles = 16; break;
        case 3: p.restitution = 0.25; p.wallBounce = 0.50;
                p.cohesion = 10.0;    p.particles = 16; break;
        case 4: p.restitution = 0.35; p.wallBounce = 0.60;
                p.stiffness = 60.0;   p.damping = 0.80; p.particles = 8; break;
    }
    return p;
}

/* ---------- simulations ---------- */

static double rand01(void)
{
    return (double)rand() / (double)RAND_MAX;
}

static void simSolid(double radius, double domainW, double domainD, double domainH,
                     double rest, double wallB)
{
    double halfW = domainW * 0.5, halfD = domainD * 0.5;
    double x = 0.0, y = domainH * 0.6, z = 0.0;
    double vx = 1.6, vy = 0.0, vz = 1.2;   /* gentle drift so 3D bounces show */
    fcount = 1;
    for (int f = 0; f < FRAMES; f++) {
        vy -= G * DT;
        double air = pow(0.995, 1.0 / objMass);
        vx *= air; vz *= air; vy *= pow(0.998, 1.0 / objMass);
        x += vx * DT; y += vy * DT; z += vz * DT;
        if (y - radius < GROUND_Y) {
            y = GROUND_Y + radius;
            vy = -vy * rest;
            vx *= 0.90; vz *= 0.90;
        }
        if (y + radius > domainH) {
            y = domainH - radius;
            vy = -vy * wallB;
        }
        if (x - radius < -halfW) { x = -halfW + radius; vx = -vx * wallB; }
        if (x + radius >  halfW) { x =  halfW - radius; vx = -vx * wallB; }
        if (z - radius < -halfD) { z = -halfD + radius; vz = -vz * wallB; }
        if (z + radius >  halfD) { z =  halfD - radius; vz = -vz * wallB; }
        fx[f][0] = x; fy[f][0] = y; fz[f][0] = z;
    }
}

static void simAir(Preset p, double domainW, double domainD, double domainH,
                   double density)
{
    static double px[MAXP], py[MAXP], pz[MAXP], vx[MAXP], vy[MAXP], vz[MAXP];
    int n = p.particles; fcount = n;
    double halfW = domainW * 0.5, halfD = domainD * 0.5;
    if (density < 0.05) density = 0.05;
    double buoy = p.buoyancy / density;   /* denser gas rises more slowly */
    double drag = pow(0.998, density);    /* and loses energy sooner      */
    for (int i = 0; i < n; i++) {
        px[i] = -halfW + domainW * (0.08 + 0.84 * rand01());
        py[i] = domainH * (0.55 + 0.25 * rand01());
        pz[i] = -halfD + domainD * (0.08 + 0.84 * rand01());
        vx[i] = 0; vy[i] = 0; vz[i] = 0;
    }
    for (int f = 0; f < FRAMES; f++) {
        double wind = 0.6 * sin(f * DT * 2.0) / density / objMass;
        for (int i = 0; i < n; i++) {
            /* Buoyant rise scales down with mass, but always stays upward. */
            vy[i] += (buoy / objMass) * DT;
            vx[i] += (wind + (rand01() - 0.5) * 0.4 / density) * DT;
            vz[i] += ((rand01() - 0.5) * 0.4 / density) * DT;
            vy[i] += (rand01() - 0.5) * 0.2 / density * DT;
            vy[i] *= drag;
            px[i] += vx[i] * DT; py[i] += vy[i] * DT; pz[i] += vz[i] * DT;
            if (py[i] < GROUND_Y) {
                py[i] = GROUND_Y; vy[i] = -vy[i] * p.restitution;
                vx[i] *= 0.8; vz[i] *= 0.8;
            }
            if (py[i] > domainH) {
                py[i] = domainH; vy[i] = -vy[i] * p.wallBounce;
            }
            if (px[i] < -halfW) { px[i] = -halfW; vx[i] = -vx[i] * p.wallBounce; }
            if (px[i] >  halfW) { px[i] =  halfW; vx[i] = -vx[i] * p.wallBounce; }
            if (pz[i] < -halfD) { pz[i] = -halfD; vz[i] = -vz[i] * p.wallBounce; }
            if (pz[i] >  halfD) { pz[i] =  halfD; vz[i] = -vz[i] * p.wallBounce; }
            fx[f][i] = px[i]; fy[f][i] = py[i]; fz[f][i] = pz[i];
        }
    }
}

static void simWater(Preset p, double radius, double domainW, double domainD,
                     double domainH, double density)
{
    static double px[MAXP], py[MAXP], pz[MAXP], vx[MAXP], vy[MAXP], vz[MAXP];
    int n = p.particles; fcount = n;
    double halfW = domainW * 0.5, halfD = domainD * 0.5;
    if (density < 0.05) density = 0.05;
    double cohesion = p.cohesion * density; /* denser liquid clumps harder */
    cohesion /= objMass;
    if (cohesion > 100.0) cohesion = 100.0;  /* above this the time step blows up */
    double drag = pow(0.98, density / objMass);       /* and damps motion more       */
    double cx = 0.0, cy = domainH * 0.6, cz = 0.0;
    for (int i = 0; i < n; i++) {
        /* Uniform random point in a 3D ball */
        double u  = rand01() * 2.0 - 1.0;
        double a  = rand01() * 2.0 * 3.14159265;
        double s  = sqrt(1.0 - u * u);
        double rr = radius * cbrt(rand01());
        px[i] = cx + rr * s * cos(a);
        py[i] = cy + rr * u;
        pz[i] = cz + rr * s * sin(a);
        vx[i] = 0; vy[i] = 0; vz[i] = 0;
    }
    for (int f = 0; f < FRAMES; f++) {
        for (int i = 0; i < n; i++) vy[i] -= G * DT;
        for (int i = 0; i < n; i++)
            for (int j = i + 1; j < n; j++) {
                double dx = px[j] - px[i], dy = py[j] - py[i], dz = pz[j] - pz[i];
                double d = sqrt(dx*dx + dy*dy + dz*dz) + 1e-6;
                if (d > 1.6) continue;
                double rest = 0.45;
                double fspring = cohesion * (d - rest);
                double fxn = dx / d * fspring, fyn = dy / d * fspring, fzn = dz / d * fspring;
                vx[i] += fxn * DT * 0.5; vy[i] += fyn * DT * 0.5; vz[i] += fzn * DT * 0.5;
                vx[j] -= fxn * DT * 0.5; vy[j] -= fyn * DT * 0.5; vz[j] -= fzn * DT * 0.5;
            }
        for (int i = 0; i < n; i++) {
            vx[i] *= drag; vz[i] *= drag;
            px[i] += vx[i] * DT; py[i] += vy[i] * DT; pz[i] += vz[i] * DT;
            if (py[i] < GROUND_Y) {
                py[i] = GROUND_Y; vy[i] = -vy[i] * p.restitution;
                vx[i] *= 0.85; vz[i] *= 0.85;
                if (fabs(vy[i]) < 0.5) vy[i] = 0;
            }
            if (py[i] > domainH) { py[i] = domainH; vy[i] = -vy[i] * p.wallBounce; }
            if (px[i] < -halfW) { px[i] = -halfW; vx[i] = -vx[i] * p.wallBounce; }
            if (px[i] >  halfW) { px[i] =  halfW; vx[i] = -vx[i] * p.wallBounce; }
            if (pz[i] < -halfD) { pz[i] = -halfD; vz[i] = -vz[i] * p.wallBounce; }
            if (pz[i] >  halfD) { pz[i] =  halfD; vz[i] = -vz[i] * p.wallBounce; }
            fx[f][i] = px[i]; fy[f][i] = py[i]; fz[f][i] = pz[i];
        }
    }
}

static void simJelly(Preset p, double radius, double domainW, double domainD,
                     double domainH)
{
    static double px[MAXP], py[MAXP], pz[MAXP], vx[MAXP], vy[MAXP], vz[MAXP];
    int n = p.particles + 1;               /* center node + shell nodes */
    int center = p.particles;
    fcount = n;
    double halfW = domainW * 0.5, halfD = domainD * 0.5;
    double cx = 0.0, cy = domainH * 0.6, cz = 0.0;

    /* Shell nodes on a Fibonacci sphere, so the blob fills 3D. */
    for (int i = 0; i < p.particles; i++) {
        double t = (i + 0.5) / p.particles;
        double u = 1.0 - 2.0 * t;
        double s = sqrt(1.0 - u * u);
        double a = i * 2.399963229728653;
        px[i] = cx + radius * s * cos(a);
        py[i] = cy + radius * u;
        pz[i] = cz + radius * s * sin(a);
        vx[i] = 0; vy[i] = 0; vz[i] = 0;
    }
    px[center] = cx; py[center] = cy; pz[center] = cz;
    vx[center] = 0; vy[center] = 0; vz[center] = 0;

    /* Connect each shell node to its two nearest neighbours (rest = initial distance). */
    static int sa[2 * MAXP], sb[2 * MAXP];
    static double srest[2 * MAXP];
    int nspring = 0;
    for (int i = 0; i < p.particles; i++) {
        int best1 = -1, best2 = -1;
        double d1 = 1e30, d2 = 1e30;
        for (int j = 0; j < p.particles; j++) {
            if (j == i) continue;
            double dx = px[j] - px[i], dy = py[j] - py[i], dz = pz[j] - pz[i];
            double d = sqrt(dx*dx + dy*dy + dz*dz);
            if (d < d1) { d2 = d1; best2 = best1; d1 = d; best1 = j; }
            else if (d < d2) { d2 = d; best2 = j; }
        }
        if (best1 >= 0 && nspring < 2 * MAXP) { sa[nspring] = i; sb[nspring] = best1; srest[nspring] = d1; nspring++; }
        if (best2 >= 0 && nspring < 2 * MAXP) { sa[nspring] = i; sb[nspring] = best2; srest[nspring] = d2; nspring++; }
    }

    double k = p.stiffness / objMass, damp = p.damping / objMass;
    for (int f = 0; f < FRAMES; f++) {
        double fcx = 0, fcy = 0, fcz = 0;
        for (int i = 0; i < p.particles; i++) vy[i] -= G * DT;
        for (int i = 0; i < p.particles; i++) {
            double dx = px[center] - px[i], dy = py[center] - py[i], dz = pz[center] - pz[i];
            double d = sqrt(dx*dx + dy*dy + dz*dz) + 1e-6;
            double f = k * (d - radius) / d;
            double fx_ = dx * f, fy_ = dy * f, fz_ = dz * f;
            vx[i] += fx_ * DT; vy[i] += fy_ * DT; vz[i] += fz_ * DT;
            fcx -= fx_; fcy -= fy_; fcz -= fz_;
        }
        vx[center] += fcx * DT * 0.5;
        vy[center] += fcy * DT * 0.5 - G * DT;
        vz[center] += fcz * DT * 0.5;
        for (int s = 0; s < nspring; s++) {
            int a = sa[s], b = sb[s];
            double dx = px[b] - px[a], dy = py[b] - py[a], dz = pz[b] - pz[a];
            double d = sqrt(dx*dx + dy*dy + dz*dz) + 1e-6;
            double f = k * 0.4 * (d - srest[s]);
            double fxk = dx / d * f * DT * 0.5;
            double fyk = dy / d * f * DT * 0.5;
            double fzk = dz / d * f * DT * 0.5;
            vx[a] += fxk; vy[a] += fyk; vz[a] += fzk;
            vx[b] -= fxk; vy[b] -= fyk; vz[b] -= fzk;
        }
        vx[center] *= (1 - damp * DT * 0.5);
        vy[center] *= (1 - damp * DT * 0.5);
        vz[center] *= (1 - damp * DT * 0.5);
        px[center] += vx[center] * DT; py[center] += vy[center] * DT; pz[center] += vz[center] * DT;
        for (int i = 0; i < p.particles; i++) {
            px[i] += vx[i] * DT; py[i] += vy[i] * DT; pz[i] += vz[i] * DT;
            vx[i] *= (1 - damp * DT); vy[i] *= (1 - damp * DT); vz[i] *= (1 - damp * DT);
            if (py[i] - 0.08 < GROUND_Y) { py[i] = GROUND_Y + 0.08; vy[i] = -vy[i] * p.restitution; vx[i] *= 0.8; vz[i] *= 0.8; }
            if (py[i] + 0.08 > domainH) { py[i] = domainH - 0.08; vy[i] = -vy[i] * p.wallBounce; }
            if (px[i] < -halfW + 0.1) { px[i] = -halfW + 0.1; vx[i] = -vx[i] * p.wallBounce; }
            if (px[i] >  halfW - 0.1) { px[i] =  halfW - 0.1; vx[i] = -vx[i] * p.wallBounce; }
            if (pz[i] < -halfD + 0.1) { pz[i] = -halfD + 0.1; vz[i] = -vz[i] * p.wallBounce; }
            if (pz[i] >  halfD - 0.1) { pz[i] =  halfD - 0.1; vz[i] = -vz[i] * p.wallBounce; }
        }
        double cr = radius * 0.3;
        if (py[center] - cr < GROUND_Y) { py[center] = GROUND_Y + cr; vy[center] = -vy[center] * p.restitution; }
        if (py[center] + cr > domainH) { py[center] = domainH - cr; vy[center] = -vy[center] * p.wallBounce; }
        if (px[center] - cr < -halfW) { px[center] = -halfW + cr; vx[center] = -vx[center] * p.wallBounce; }
        if (px[center] + cr >  halfW) { px[center] =  halfW - cr; vx[center] = -vx[center] * p.wallBounce; }
        if (pz[center] - cr < -halfD) { pz[center] = -halfD + cr; vz[center] = -vz[center] * p.wallBounce; }
        if (pz[center] + cr >  halfD) { pz[center] =  halfD - cr; vz[center] = -vz[center] * p.wallBounce; }
        for (int i = 0; i < fcount; i++) { fx[f][i] = px[i]; fy[f][i] = py[i]; fz[f][i] = pz[i]; }
    }
}

/* ---------- exporters ---------- */

static void writeFramesPython(FILE *f)
{
    fprintf(f, "FRAMES = [\n");
    for (int fr = 0; fr < FRAMES; fr++) {
        fprintf(f, "  [");
        for (int i = 0; i < fcount; i++)
            fprintf(f, "[%.3f, %.3f]%s", fx[fr][i], fy[fr][i],
                    (i + 1 < fcount) ? ", " : "");
        fprintf(f, "]%s\n", (fr + 1 < FRAMES) ? "," : "");
    }
    fprintf(f, "]\n");
}

static void writeFramesPython3D(FILE *f)
{
    /* Blender axes: X = width, Y = depth, Z = height. */
    fprintf(f, "FRAMES = [\n");
    for (int fr = 0; fr < FRAMES; fr++) {
        fprintf(f, "  [");
        for (int i = 0; i < fcount; i++)
            fprintf(f, "[%.3f, %.3f, %.3f]%s", fx[fr][i], fz[fr][i], fy[fr][i],
                    (i + 1 < fcount) ? ", " : "");
        fprintf(f, "]%s\n", (fr + 1 < FRAMES) ? "," : "");
    }
    fprintf(f, "]\n");
}

static int exportBlender(const char *folder)
{
    char path[256];
    snprintf(path, sizeof path, "%s/blender_animation.py", folder);
    FILE *f = fopen(path, "w");
    if (!f) return 0;
    fprintf(f,
"# Frisyics export - 3D animation for Blender\n"
"# HOW TO USE: open Blender -> Scripting tab -> New -> paste -> Run Script\n"
"# Then press SPACE in the viewport to play the animation.\n"
"# BOX_W x BOX_D x BOX_H is the 3D boundary box the particles animate inside.\n"
"import bpy\n\n");
    fprintf(f, "POINTS_PER_FRAME = %d\nFPS = %d\nSTATE = '%s'\nBOX_SHAPE = %d\nBOX_W = %.3f\nBOX_D = %.3f\nBOX_H = %.3f\nDENSITY = %.3f\n",
            fcount, FPS, stateName, shapeIsBox, boxW, boxD, boxH, fluidDensity);
    writeFramesPython3D(f);
    fprintf(f, "\nscene = bpy.context.scene\n");
    fprintf(f, "scene.frame_start = 1\nscene.frame_end = %d\n", FRAMES);
    fprintf(f, "scene.render.fps = FPS\n\n");
    fprintf(f,
"for obj in [o for o in bpy.data.objects if o.name.startswith(\"HF_\")]:\n"
"    bpy.data.objects.remove(obj)\n\n");
    fprintf(f, "radius = %.3f\n\n", objRadius);
    fprintf(f,
"# 3D boundary box outline (wireframe cube)\n"
"bpy.ops.mesh.primitive_cube_add(size=1, location=(0, 0, BOX_H / 2))\n"
"bounds = bpy.context.active_object\n"
"bounds.name = \"HF_Bounds\"\n"
"bounds.dimensions = (BOX_W, BOX_D, BOX_H)\n"
"bounds.display_type = 'WIRE'\n\n");
    fprintf(f,
"for p in range(POINTS_PER_FRAME):\n"
"    if STATE == 'solid' and BOX_SHAPE:\n"
"        bpy.ops.mesh.primitive_cube_add(size=1, location=(0, 0, 0))\n"
"        obj = bpy.context.active_object\n"
"        obj.dimensions = (radius * 2, radius * 2, radius * 2)\n"
"    else:\n"
"        bpy.ops.mesh.primitive_uv_sphere_add(radius=radius, location=(0, 0, 0))\n"
"        obj = bpy.context.active_object\n"
"    obj.name = \"HF_pt_%%02d\" %% p\n"
"    for f, pts in enumerate(FRAMES):\n"
"        x, depth, height = pts[p][0], pts[p][1], pts[p][2]\n"
"        obj.location = (x, depth, height)\n"
"        obj.keyframe_insert(data_path=\"location\", frame=f + 1)\n");
    int ok = !ferror(f);
    return (fclose(f) == 0) && ok;
}

static int exportPython(const char *folder)
{
    char path[256];
    snprintf(path, sizeof path, "%s/animation_python.py", folder);
    FILE *f = fopen(path, "w");
    if (!f) return 0;
    fprintf(f,
"# Frisyics export - Python animation (tkinter, no installs)\n"
"# Run with:  python animation_python.py\n"
"# BOX_W x BOX_H is the boundary box the particles animate inside.\n"
"import tkinter as tk\n\n");
    fprintf(f, "POINTS_PER_FRAME = %d\nFPS = %d\nSTATE = '%s'\nBOX_SHAPE = %d\nBOX_W = %.3f\nBOX_H = %.3f\nDENSITY = %.3f\n",
            fcount, FPS, stateName, shapeIsBox, boxW, boxH, fluidDensity);
    fprintf(f, "RADIUS = %.3f\n", objRadius);
    writeFramesPython(f);
    fprintf(f,
"\nW, H = 860, 620\n"
"PAD = 28\n"
"root = tk.Tk()\n"
"root.title('Frisyics - %%s' %% STATE)\n"
"canvas = tk.Canvas(root, width=W, height=H, bg='#0b0e14', highlightthickness=0)\n"
"canvas.pack()\n"
"SCALE = min((W - 2*PAD) / BOX_W, (H - 2*PAD) / BOX_H)\n"
"OX = (W - BOX_W * SCALE) / 2\n"
"OY = (H - BOX_H * SCALE) / 2\n"
"def world(p):\n"
"    x, y = p\n"
"    return OX + (x + BOX_W/2) * SCALE, OY + (BOX_H - y) * SCALE\n\n"
"bx0, by0 = world((-BOX_W/2, BOX_H))\n"
"bx1, by1 = world((BOX_W/2, 0))\n"
"canvas.create_rectangle(bx0, by0, bx1, by1, outline='#4a5875', width=2)\n"
"COLORS = {'solid': '#ff6b6b', 'air': '#6bd0ff', 'water': '#4dd2c5', 'jelly': '#ff9ff3'}\n"
"COLOR = COLORS.get(STATE, '#ff9ff3')\n"
"dots = [canvas.create_oval(0,0,0,0, fill=COLOR, outline='') for _ in range(POINTS_PER_FRAME)]\n"
"label = canvas.create_text(14, 14, anchor='nw', text='', fill='#d6e0f0')\n\n"
"idx = [0]\n"
"r = max(3, RADIUS * SCALE) if STATE == 'solid' else 6\n"
"def step():\n"
"    pts = FRAMES[idx[0]]\n"
"    for i, d in enumerate(dots):\n"
"        px, py = world(pts[i])\n"
"        canvas.coords(d, px-r, py-r, px+r, py+r)\n"
"    canvas.itemconfig(label, text='State: %%s | Box: %%.1f x %%.1f m | frame %%d / %%d' %% (STATE, BOX_W, BOX_H, idx[0]+1, len(FRAMES)))\n"
"    idx[0] += 1\n"
"    if idx[0] >= len(FRAMES):\n"
"        idx[0] = 0\n"
"    root.after(max(1, int(1000/FPS)), step)\n"
"step()\n"
"root.mainloop()\n");
    int ok = !ferror(f);
    return (fclose(f) == 0) && ok;
}

static int exportJS(const char *folder)
{
    char path[256];
    snprintf(path, sizeof path, "%s/animation_js.html", folder);
    FILE *f = fopen(path, "w");
    if (!f) return 0;
    fprintf(f,
"<!DOCTYPE html><html><head><meta charset='utf-8'>"
"<title>Frisyics</title>"
"<style>body{margin:0;background:#111;color:#eee;font-family:sans-serif}"
"canvas{display:block;margin:40px auto;background:#0b0e14}</style></head><body>\n"
"<canvas id='c' width='860' height='620'></canvas>\n<script>\n");
    fprintf(f, "const POINTS_PER_FRAME = %d;\nconst FPS = %d;\nconst STATE = '%s';\nconst BOX_W = %.3f;\nconst BOX_H = %.3f;\nconst DENSITY = %.3f;\nconst RADIUS = %.3f;\n",
            fcount, FPS, stateName, boxW, boxH, fluidDensity, objRadius);
    fprintf(f, "const ");
    writeFramesPython(f);
    fprintf(f,
";\n"
"const cv = document.getElementById('c');\n"
"const ctx = cv.getContext('2d');\n"
"const PAD = 28;\n"
"const SCALE = Math.min((cv.width - 2*PAD) / BOX_W, (cv.height - 2*PAD) / BOX_H);\n"
"const OX = (cv.width - BOX_W * SCALE) / 2;\n"
"const OY = (cv.height - BOX_H * SCALE) / 2;\n"
"function world(p){ return [OX + (p[0] + BOX_W/2) * SCALE, OY + (BOX_H - p[1]) * SCALE]; }\n"
"let idx = 0;\n"
"function frame(){\n"
"  ctx.fillStyle = '#0b0e14'; ctx.fillRect(0,0,cv.width,cv.height);\n"
"  ctx.strokeStyle = '#4a5875'; ctx.lineWidth = 2;\n"
"  ctx.strokeRect(OX, OY, BOX_W * SCALE, BOX_H * SCALE);\n"
"  const pts = FRAMES[idx];\n"
"  for (let i = 0; i < POINTS_PER_FRAME; i++){\n"
"    const [px,py] = world(pts[i]);\n"
"    ctx.fillStyle = STATE==='solid'?'#ff6b6b': STATE==='air'?'#6bd0ff': STATE==='water'?'#4dd2c5':'#ff9ff3';\n"
"    ctx.beginPath(); ctx.arc(px,py,STATE==='solid'?Math.max(3,RADIUS*SCALE):6,0,Math.PI*2); ctx.fill();\n"
"  }\n"
"  ctx.fillStyle = '#d6e0f0';\n"
"  ctx.fillText('State: '+STATE+' | Box: '+BOX_W.toFixed(1)+' x '+BOX_H.toFixed(1)+' m | frame '+(idx+1)+' / '+FRAMES.length, 14, 22);\n"
"  idx++; if (idx >= FRAMES.length) idx = 0;\n"
"  setTimeout(frame, 1000/FPS);\n"
"}\nframe();\n</script></body></html>\n");
    int ok = !ferror(f);
    return (fclose(f) == 0) && ok;
}

/* ---------- GUI ---------- */

#define IDC_STATE_SOLID 101
#define IDC_STATE_AIR   102
#define IDC_STATE_WATER 103
#define IDC_STATE_JELLY 104

#define IDC_RADIUS      111
#define IDC_WIDTH       112
#define IDC_HEIGHT      113
#define IDC_MASS        114
#define IDC_PARTICLES   115
#define IDC_DENSITY     116
#define IDC_DEPTH       117

#define IDC_EXP_BLENDER 121
#define IDC_EXP_PYTHON  122
#define IDC_EXP_JS      123
#define IDC_EXP_ALL     124

#define IDC_BTN_GO      130
#define IDC_BTN_PREVIEW 131
#define IDC_LOG         140
#define IDC_STATUS      150
#define IDC_PREVIEW     160

static HWND hLog, hStatus, hPreview;
static HWND hRadius, hWidth, hDepth, hHeight, hMass, hDensity, hParticles;

/* Preview keeps its own snapshot, so it only changes when Generate Preview is clicked. */
#define PREVIEW_TIMER_ID 1
static double previewFx[FRAMES][MAXP], previewFy[FRAMES][MAXP];
static int    previewHasData = 0;
static int    previewFrame = 0;
static int    previewFcount = 1;
static int    previewStateId = 1;
static char   previewState[32] = "solid";
static double previewBoxW = 12.0, previewBoxD = 10.0, previewBoxH = 10.0;
static double previewRadius = 0.5;
static double previewDensity = 1.0;
static double previewMass = 1.0;

static void logAdd(const char *text)
{
    int len = GetWindowTextLengthA(hLog);
    SendMessageA(hLog, EM_SETSEL, (WPARAM)len, (LPARAM)len);
    SendMessageA(hLog, EM_REPLACESEL, 0, (LPARAM)text);
    SendMessageA(hLog, EM_REPLACESEL, 0, (LPARAM)"\r\n");
    SendMessageA(hLog, EM_LINESCROLL, 0, (LPARAM)10000);
}

static void statusSet(const char *text)
{
    SetWindowTextA(hStatus, text);
}

static double getEditDouble(HWND hEdit, double deflt)
{
    char buf[64];
    GetWindowTextA(hEdit, buf, sizeof(buf));
    double v = deflt;
    if (buf[0] != '\0') {
        double d;
        if (sscanf(buf, "%lf", &d) == 1 && d > 0) v = d;
    }
    return v;
}

static int getEditInt(HWND hEdit, int deflt)
{
    char buf[64];
    GetWindowTextA(hEdit, buf, sizeof(buf));
    int v = deflt;
    if (buf[0] != '\0') {
        int d;
        if (sscanf(buf, "%d", &d) == 1 && d > 0) v = d;
    }
    return v;
}

static int checkedRadio(HWND hDlg, int idFirst, int idLast)
{
    for (int id = idFirst; id <= idLast; id++) {
        HWND h = GetDlgItem(hDlg, id);
        if (h && SendMessage(h, BM_GETCHECK, 0, 0) == BST_CHECKED)
            return id;
    }
    return idFirst;
}

static void simulateFromControls(HWND hWnd)
{
    /* Fixed seed: same inputs give the same animation for preview and export. */
    srand(12345);
    int stateIdChosen = 1;
    int rid = checkedRadio(hWnd, IDC_STATE_SOLID, IDC_STATE_JELLY);
    if      (rid == IDC_STATE_SOLID)  { stateIdChosen = 1; strcpy(stateName, "solid"); }
    else if (rid == IDC_STATE_AIR)    { stateIdChosen = 2; strcpy(stateName, "air"); }
    else if (rid == IDC_STATE_WATER)  { stateIdChosen = 3; strcpy(stateName, "water"); }
    else                              { stateIdChosen = 4; strcpy(stateName, "jelly"); }
    stateId = stateIdChosen;

    double radius  = getEditDouble(hRadius, 0.5);
    boxW           = getEditDouble(hWidth, 12.0);
    boxD           = getEditDouble(hDepth, 10.0);
    boxH           = getEditDouble(hHeight, 10.0);
    fluidDensity   = getEditDouble(hDensity, 1.0);
    if (boxW < 0.5) boxW = 0.5;
    if (boxD < 0.5) boxD = 0.5;
    if (boxH < 0.5) boxH = 0.5;
    if (boxW > 1000) boxW = 1000;
    if (boxD > 1000) boxD = 1000;
    if (boxH > 1000) boxH = 1000;
    if (radius < 0.05) radius = 0.05;
    objMass = getEditDouble(hMass, 1.0);
    if (objMass < 0.1) objMass = 0.1;
    if (objMass > 10.0) objMass = 10.0;
    if (fluidDensity < 0.05) fluidDensity = 0.05;
    if (fluidDensity > 20.0) fluidDensity = 20.0;
    /* Density only applies to Air and Water; keep neutral for Solid/Jelly exports. */
    if (stateIdChosen == 1 || stateIdChosen == 4) fluidDensity = 1.0;

    int particles = getEditInt(hParticles, 16);
    if (particles > MAXP) particles = MAXP;
    if (particles < 1) particles = 1;

    /* Keep the object/blob inside the 3D boundary box. */
    double minDim = boxW < boxD ? boxW : boxD;
    if (boxH < minDim) minDim = boxH;
    double maxR = 0.45 * minDim;
    if (radius > maxR) radius = maxR;
    objRadius = radius;
    shapeIsBox = 0;

    Preset p = presetFor(stateIdChosen);
    if (stateIdChosen == 4 && particles > MAXP - 1) particles = MAXP - 1;
    p.particles = particles;

    if (stateIdChosen == 1) {
        simSolid(radius, boxW, boxD, boxH, p.restitution, p.wallBounce);
    } else if (stateIdChosen == 2) {
        simAir(p, boxW, boxD, boxH, fluidDensity);
    } else if (stateIdChosen == 3) {
        simWater(p, radius, boxW, boxD, boxH, fluidDensity);
    } else {
        simJelly(p, radius, boxW, boxD, boxH);
    }
}

static void runGo(HWND hWnd)
{
    _mkdir("exports");
    simulateFromControls(hWnd);

    char msg[256], dens[40];
    if (stateId == 2 || stateId == 3)
        snprintf(dens, sizeof dens, "density=%.2f", fluidDensity);
    else
        strcpy(dens, "density=n/a");
    snprintf(msg, sizeof msg, "State: %s | mass %.2f kg | box %.2f x %.2f x %.2f m (W x D x H) | radius=%.2f | %s | particles=%d",
             stateName, objMass, boxW, boxD, boxH, objRadius, dens, fcount);
    logAdd(msg);
    logAdd("Simulation done.");

    int eid = checkedRadio(hWnd, IDC_EXP_BLENDER, IDC_EXP_ALL);
    static int (*const exporters[3])(const char *) = { exportBlender, exportPython, exportJS };
    static const char *const files[3] = { "blender_animation.py", "animation_python.py", "animation_js.html" };
    int failed = 0;
    for (int i = 0; i < 3; i++) {
        if (eid != IDC_EXP_ALL && eid != IDC_EXP_BLENDER + i) continue;
        int ok = exporters[i]("exports");
        snprintf(msg, sizeof msg, "  %s exports/%s", ok ? "->" : "FAILED:", files[i]);
        logAdd(msg);
        if (!ok) failed = 1;
    }

    statusSet(failed ? "Export failed. Check that the exports folder is writable."
                     : "Done - files written to exports/");
    logAdd("------------------------------");
}

static COLORREF stateColor(int st)
{
    switch (st) {
        case 1: return RGB(255, 107, 107);
        case 2: return RGB(107, 208, 255);
        case 3: return RGB(77, 210, 197);
        default: return RGB(255, 159, 243);
    }
}

static void drawPreview(HDC hdc, int w, int h)
{
    if (w <= 0 || h <= 0) return;

    RECT rc = {0, 0, w, h};
    HDC mem = CreateCompatibleDC(hdc);
    HBITMAP bmp = CreateCompatibleBitmap(hdc, w, h);
    HGDIOBJ oldBmp = SelectObject(mem, bmp);

    HBRUSH bg = CreateSolidBrush(RGB(10, 13, 20));
    FillRect(mem, &rc, bg);
    DeleteObject(bg);
    SetBkMode(mem, TRANSPARENT);
    HFONT font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
    HGDIOBJ oldFont = SelectObject(mem, font);

    if (!previewHasData) {
        SetTextColor(mem, RGB(150, 165, 190));
        RECT r1 = {0, h/2 - 30, w, h/2 - 4};
        DrawTextA(mem, "Animation Preview", -1, &r1, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SetTextColor(mem, RGB(110, 125, 150));
        RECT r2 = {0, h/2, w, h/2 + 44};
        DrawTextA(mem, "Choose settings, then click \"Generate Preview\".", -1, &r2, DT_CENTER | DT_WORDBREAK);
    } else {
        int pad = 26, topPad = 34, bottomPad = 18;
        int availW = w - 2 * pad;
        int availH = h - topPad - bottomPad;
        if (availW < 10) availW = 10;
        if (availH < 10) availH = 10;
        double scaleX = (double)availW / previewBoxW;
        double scaleY = (double)availH / previewBoxH;
        double scale = scaleX < scaleY ? scaleX : scaleY;
        int bw = (int)(previewBoxW * scale + 0.5);
        int bh = (int)(previewBoxH * scale + 0.5);
        int left = (w - bw) / 2;
        int top = topPad + (availH - bh) / 2;
        int right = left + bw;
        int bottom = top + bh;

        RECT inner = {left, top, right, bottom};
        HBRUSH innerBrush = CreateSolidBrush(RGB(15, 20, 32));
        FillRect(mem, &inner, innerBrush);
        DeleteObject(innerBrush);

        HPEN borderPen = CreatePen(PS_SOLID, 2, RGB(74, 88, 117));
        HGDIOBJ oldPen = SelectObject(mem, borderPen);
        HGDIOBJ oldBrush = SelectObject(mem, GetStockObject(NULL_BRUSH));
        Rectangle(mem, left, top, right, bottom);
        SelectObject(mem, oldBrush);
        SelectObject(mem, oldPen);
        DeleteObject(borderPen);

        COLORREF col = stateColor(previewStateId);
        HBRUSH pbrush = CreateSolidBrush(col);
        HPEN ppen = CreatePen(PS_SOLID, 1, col);
        HGDIOBJ op = SelectObject(mem, ppen);
        HGDIOBJ ob = SelectObject(mem, pbrush);
        for (int i = 0; i < previewFcount && i < MAXP; i++) {
            double wx = previewFx[previewFrame][i];
            double wy = previewFy[previewFrame][i];
            int cx = left + (int)((wx + previewBoxW / 2.0) * scale + 0.5);
            int cy = bottom - (int)(wy * scale + 0.5);
            int pr;
            if (previewStateId == 1) {
                pr = (int)(previewRadius * scale + 0.5);
                if (pr < 3) pr = 3;
            } else {
                pr = 4;
            }
            Ellipse(mem, cx - pr, cy - pr, cx + pr, cy + pr);
        }
        SelectObject(mem, ob);
        SelectObject(mem, op);
        DeleteObject(ppen);
        DeleteObject(pbrush);

        char hud[288], dens[40];
        if (previewStateId == 2 || previewStateId == 3)
            snprintf(dens, sizeof dens, "Density: %.2f", previewDensity);
        else
            strcpy(dens, "Density: n/a");
        snprintf(hud, sizeof hud, "State: %s   |   %.1f kg (weight %.1f N)   |   Box: %.1f x %.1f x %.1f m   |   %s   |   Frame %d / %d",
                 previewState, previewMass, previewMass * G, previewBoxW, previewBoxD, previewBoxH, dens, previewFrame + 1, FRAMES);
        SetTextColor(mem, RGB(214, 224, 240));
        RECT tr = {12, 8, w - 12, 28};
        DrawTextA(mem, hud, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }

    BitBlt(hdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
    SelectObject(mem, oldFont);
    SelectObject(mem, oldBmp);
    DeleteObject(bmp);
    DeleteDC(mem);
}

static void paintPreview(HWND hWnd, HDC hdc)
{
    RECT rc;
    GetClientRect(hWnd, &rc);
    drawPreview(hdc, rc.right - rc.left, rc.bottom - rc.top);
}

static LRESULT CALLBACK PreviewWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_TIMER:
        if (wParam == PREVIEW_TIMER_ID && previewHasData) {
            previewFrame++;
            if (previewFrame >= FRAMES) previewFrame = 0;
            InvalidateRect(hWnd, NULL, FALSE);
        }
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        paintPreview(hWnd, hdc);
        EndPaint(hWnd, &ps);
        return 0;
    }
    case WM_PRINTCLIENT:
        paintPreview(hWnd, (HDC)wParam);
        return 0;
    case WM_DESTROY:
        KillTimer(hWnd, PREVIEW_TIMER_ID);
        return 0;
    }
    return DefWindowProcA(hWnd, msg, wParam, lParam);
}

static void generatePreview(HWND hWnd)
{
    simulateFromControls(hWnd);
    memcpy(previewFx, fx, sizeof(previewFx));
    memcpy(previewFy, fy, sizeof(previewFy));
    previewFcount = fcount;
    previewStateId = stateId;
    strncpy(previewState, stateName, sizeof(previewState) - 1);
    previewState[sizeof(previewState) - 1] = '\0';
    previewBoxW = boxW;
    previewBoxD = boxD;
    previewBoxH = boxH;
    previewRadius = objRadius;
    previewDensity = fluidDensity;
    previewMass = objMass;
    previewHasData = 1;
    previewFrame = 0;

    if (hPreview) {
        SetTimer(hPreview, PREVIEW_TIMER_ID, (UINT)(1000 / FPS), NULL);
        InvalidateRect(hPreview, NULL, FALSE);
        UpdateWindow(hPreview);
    }

    char msg[256], dens[40];
    if (previewStateId == 2 || previewStateId == 3)
        snprintf(dens, sizeof dens, "density %.2f", previewDensity);
    else
        strcpy(dens, "density n/a");
    snprintf(msg, sizeof msg, "Preview generated: %s | box %.2f x %.2f x %.2f m (W x D x H) | %s | particles %d",
             previewState, previewBoxW, previewBoxD, previewBoxH, dens, previewFcount);
    logAdd(msg);
    statusSet("Preview generated. Change settings, then click Generate Preview again.");
}

static void updateDensityState(HWND hWnd)
{
    int isFluid = SendDlgItemMessage(hWnd, IDC_STATE_AIR, BM_GETCHECK, 0, 0) == BST_CHECKED ||
                  SendDlgItemMessage(hWnd, IDC_STATE_WATER, BM_GETCHECK, 0, 0) == BST_CHECKED;
    if (hDensity) EnableWindow(hDensity, isFluid);
    if (hParticles) EnableWindow(hParticles,
        SendDlgItemMessage(hWnd, IDC_STATE_SOLID, BM_GETCHECK, 0, 0) != BST_CHECKED);
}

static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_CREATE: {
        InitCommonControls();
        int leftX = 12, leftW = 190;
        int rightX = 212, rightW = 958;

        /* ---- left column: state + settings ---- */
        int y = 14;
        CreateWindowA("BUTTON", "Object State",
            WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
            leftX, y, leftW, 122, hWnd, (HMENU)0, NULL, NULL);
        CreateWindowA("BUTTON", "Solid (rigid)",
            WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON | WS_GROUP,
            leftX + 16, y + 22, 150, 18, hWnd, (HMENU)IDC_STATE_SOLID, NULL, NULL);
        CreateWindowA("BUTTON", "Air (gas)",
            WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
            leftX + 16, y + 44, 120, 18, hWnd, (HMENU)IDC_STATE_AIR, NULL, NULL);
        CreateWindowA("BUTTON", "Water (liquid)",
            WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
            leftX + 16, y + 66, 140, 18, hWnd, (HMENU)IDC_STATE_WATER, NULL, NULL);
        CreateWindowA("BUTTON", "Semisolid (jelly)",
            WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
            leftX + 16, y + 88, 150, 18, hWnd, (HMENU)IDC_STATE_JELLY, NULL, NULL);
        SendDlgItemMessage(hWnd, IDC_STATE_SOLID, BM_SETCHECK, BST_CHECKED, 0);

        y = 146;
        CreateWindowA("BUTTON", "Box Boundary && Object",
            WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
            leftX, y, leftW, 260, hWnd, (HMENU)0, NULL, NULL);

        int lx = leftX + 12;
        int ex = leftX + 96;
        int ew = leftW - 96 - 12;

        CreateWindowA("STATIC", "Radius:", WS_CHILD | WS_VISIBLE,
            lx, y + 22, 76, 16, hWnd, (HMENU)0, NULL, NULL);
        hRadius = CreateWindowA("EDIT", "0.5",
            WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
            ex, y + 20, ew, 20, hWnd, (HMENU)IDC_RADIUS, NULL, NULL);

        CreateWindowA("STATIC", "Box width:", WS_CHILD | WS_VISIBLE,
            lx, y + 46, 76, 16, hWnd, (HMENU)0, NULL, NULL);
        hWidth = CreateWindowA("EDIT", "12.0",
            WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
            ex, y + 44, ew, 20, hWnd, (HMENU)IDC_WIDTH, NULL, NULL);

        CreateWindowA("STATIC", "Box depth:", WS_CHILD | WS_VISIBLE,
            lx, y + 70, 76, 16, hWnd, (HMENU)0, NULL, NULL);
        hDepth = CreateWindowA("EDIT", "10.0",
            WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
            ex, y + 68, ew, 20, hWnd, (HMENU)IDC_DEPTH, NULL, NULL);

        CreateWindowA("STATIC", "Box height:", WS_CHILD | WS_VISIBLE,
            lx, y + 94, 76, 16, hWnd, (HMENU)0, NULL, NULL);
        hHeight = CreateWindowA("EDIT", "10.0",
            WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
            ex, y + 92, ew, 20, hWnd, (HMENU)IDC_HEIGHT, NULL, NULL);

        CreateWindowA("STATIC", "Mass (kg):", WS_CHILD | WS_VISIBLE,
            lx, y + 118, 76, 16, hWnd, (HMENU)0, NULL, NULL);
        hMass = CreateWindowA("EDIT", "1.0",
            WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
            ex, y + 116, ew, 20, hWnd, (HMENU)IDC_MASS, NULL, NULL);

        CreateWindowA("STATIC", "Density:", WS_CHILD | WS_VISIBLE,
            lx, y + 142, 76, 16, hWnd, (HMENU)0, NULL, NULL);
        hDensity = CreateWindowA("EDIT", "1.0",
            WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
            ex, y + 140, ew, 20, hWnd, (HMENU)IDC_DENSITY, NULL, NULL);

        CreateWindowA("STATIC", "Particles:", WS_CHILD | WS_VISIBLE,
            lx, y + 166, 76, 16, hWnd, (HMENU)0, NULL, NULL);
        hParticles = CreateWindowA("EDIT", "16",
            WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL | ES_NUMBER,
            ex, y + 164, ew, 20, hWnd, (HMENU)IDC_PARTICLES, NULL, NULL);

        CreateWindowA("STATIC",
            "Mass 0.1 to 10 kg. Density applies to Air and Water.",
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            lx, y + 190, leftW - 24, 60, hWnd, (HMENU)0, NULL, NULL);

        y = 412;
        CreateWindowA("BUTTON", "Generate Preview",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            leftX, y, leftW, 38, hWnd, (HMENU)IDC_BTN_PREVIEW, NULL, NULL);
        CreateWindowA("BUTTON", "Simulate && Export",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            leftX, y + 46, leftW, 42, hWnd, (HMENU)IDC_BTN_GO, NULL, NULL);
        CreateWindowA("STATIC",
            "Preview only refreshes when you click Generate Preview.",
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            leftX, y + 98, leftW, 44, hWnd, (HMENU)0, NULL, NULL);

        /* ---- right: animation preview panel ---- */
        int py = 14;
        CreateWindowA("BUTTON", "Animation Preview",
            WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
            rightX, py, rightW, 372, hWnd, (HMENU)0, NULL, NULL);
        hPreview = CreateWindowExA(0, "FrisyicsPreviewClass", "",
            WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
            rightX + 14, py + 24, rightW - 28, 336,
            hWnd, (HMENU)IDC_PREVIEW, NULL, NULL);
        /* Make sure the drawing surface sits above the group box frame. */
        if (hPreview)
            SetWindowPos(hPreview, HWND_TOP, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);

        /* ---- bottom right: export + log ---- */
        int by = 394, bh = 220;
        CreateWindowA("BUTTON", "Export Result As",
            WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
            rightX, by, 280, bh, hWnd, (HMENU)0, NULL, NULL);
        CreateWindowA("BUTTON", "Blender script",
            WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON | WS_GROUP,
            rightX + 16, by + 26, 140, 18, hWnd, (HMENU)IDC_EXP_BLENDER, NULL, NULL);
        CreateWindowA("BUTTON", "Python code",
            WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
            rightX + 16, by + 50, 120, 18, hWnd, (HMENU)IDC_EXP_PYTHON, NULL, NULL);
        CreateWindowA("BUTTON", "JavaScript (HTML)",
            WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
            rightX + 16, by + 74, 150, 18, hWnd, (HMENU)IDC_EXP_JS, NULL, NULL);
        CreateWindowA("BUTTON", "All three",
            WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
            rightX + 16, by + 98, 110, 18, hWnd, (HMENU)IDC_EXP_ALL, NULL, NULL);
        SendDlgItemMessage(hWnd, IDC_EXP_BLENDER, BM_SETCHECK, BST_CHECKED, 0);
        CreateWindowA("STATIC",
            "Tip: generate a preview first, then export the final animation.",
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            rightX + 16, by + 140, 248, 46, hWnd, (HMENU)0, NULL, NULL);

        int logX = rightX + 280 + 14;
        int logW = (rightX + rightW) - logX;
        CreateWindowA("BUTTON", "Output / Log",
            WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
            logX, by, logW, bh, hWnd, (HMENU)0, NULL, NULL);
        hLog = CreateWindowA("EDIT", "",
            WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_BORDER |
            ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
            logX + 14, by + 24, logW - 28, bh - 40,
            hWnd, (HMENU)IDC_LOG, NULL, NULL);

        hStatus = CreateWindowA("STATIC",
            "Ready. Choose a state and box size, then Generate Preview or Simulate && Export.",
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            12, 624, 1158, 22, hWnd, (HMENU)IDC_STATUS, NULL, NULL);

        updateDensityState(hWnd);
        logAdd("Frisyics GUI ready.");
        break;
    }

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        if (id == IDC_BTN_GO) {
            runGo(hWnd);
        } else if (id == IDC_BTN_PREVIEW) {
            generatePreview(hWnd);
        } else if (id >= IDC_STATE_SOLID && id <= IDC_STATE_JELLY) {
            updateDensityState(hWnd);
        }
        break;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hWnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nCmdShow)
{
    (void)hPrevInstance; (void)lpCmdLine;

    WNDCLASSEXA wc = {0};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInstance;
    wc.hIcon         = LoadIconA(hInstance, MAKEINTRESOURCEA(1));
    wc.hIconSm       = LoadIconA(hInstance, MAKEINTRESOURCEA(1));
    wc.hCursor       = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "FrisyicsGuiClass";
    if (!RegisterClassExA(&wc)) {
        MessageBoxA(NULL, "Failed to register window class.", "Error", MB_ICONERROR);
        return 1;
    }

    WNDCLASSEXA pwc = {0};
    pwc.cbSize        = sizeof(pwc);
    pwc.lpfnWndProc   = PreviewWndProc;
    pwc.hInstance     = hInstance;
    pwc.hCursor       = LoadCursorA(NULL, IDC_ARROW);
    pwc.hbrBackground = NULL;
    pwc.lpszClassName = "FrisyicsPreviewClass";
    if (!RegisterClassExA(&pwc)) {
        MessageBoxA(NULL, "Failed to register preview window class.", "Error", MB_ICONERROR);
        return 1;
    }

    HWND hWnd = CreateWindowA(
        "FrisyicsGuiClass",
        "Frisyics - Solid / Air / Water / Jelly",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_VISIBLE | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, 1200, 700,
        NULL, NULL, hInstance, NULL);
    if (!hWnd) {
        MessageBoxA(NULL, "Failed to create window.", "Error", MB_ICONERROR);
        return 1;
    }

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return (int)msg.wParam;
}

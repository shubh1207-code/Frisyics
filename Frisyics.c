/*
 * Physics Playground
 * A beginner-friendly C app: pick an object state (solid / air / water /
 * jelly), give structure + dimensions, then export the animation as a
 * Blender script, Python code, or JavaScript code.
 *
 * Build:  gcc physics_app.c -o physics_app.exe   (or run build.bat)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <sys/stat.h>
#include <direct.h>

/* ------------------------------------------------------------------ */
/* Basic setup                                                         */
/* ------------------------------------------------------------------ */

#define FRAMES     240            /* total simulated frames            */
#define DT         (1.0 / 60.0)    /* 60 fps                            */
#define G          9.81           /* gravity m/s^2                     */
#define MAXP       24             /* max points drawn per frame        */
#define GROUND_Y   0.0
#define WALL_L     -6.0
#define WALL_R      6.0
#define FPS        60

typedef struct { double x, y; } Vec2;

static double fx[FRAMES][MAXP], fy[FRAMES][MAXP];
static int    fcount = 1;                 /* points per frame          */
static char   stateName[32] = "solid";
static int    stateId = 0;

/* ------------------------------------------------------------------ */
/* Beginner-friendly input helpers                                      */
/* ------------------------------------------------------------------ */

static void clearBuf(void) { int c; while ((c = getchar()) != '\n' && c != EOF) {} }

/* read a line, strip newline */
static void readLine(char *buf, int size)
{
    if (!fgets(buf, size, stdin)) { buf[0] = '\0'; return; }
    size_t n = strlen(buf);
    while (n > 0 && (buf[n-1] == '\n' || buf[n-1] == '\r')) buf[--n] = '\0';
}

/* ask a double question with default; returns chosen value */
static double askDouble(const char *question, double deflt)
{
    char line[128];
    double v;
    for (;;) {
        printf("%s [default %.2f]: ", question, deflt);
        readLine(line, sizeof line);
        if (line[0] == '\0') return deflt;
        if (sscanf(line, "%lf", &v) == 1 && v > 0) return v;
        printf("  Please type a positive number, or just press Enter.\n");
    }
}

static int askInt(const char *question, int deflt)
{
    char line[128];
    int v;
    for (;;) {
        printf("%s [default %d]: ", question, deflt);
        readLine(line, sizeof line);
        if (line[0] == '\0') return deflt;
        if (sscanf(line, "%d", &v) == 1 && v > 0) return v;
        printf("  Please type a positive whole number, or just press Enter.\n");
    }
}

static int menu(const char *title, const char *options[], int n, const char *extra)
{
    int choice = 0;
    char line[128];
    for (;;) {
        printf("\n%s\n", title);
        for (int i = 0; i < n; i++) printf("  %d) %s\n", i + 1, options[i]);
        if (extra) printf("%s", extra);
        printf("Your choice: ");
        readLine(line, sizeof line);
        if (sscanf(line, "%d", &choice) == 1 && choice >= 1 && choice <= n) return choice;
        printf("  Please choose a number from the list.\n");
    }
}

static void banner(void)
{
    printf("=====================================================\n");
    printf("        PHYSICS PLAYGROUND  -  physics app in C\n");
    printf("=====================================================\n");
    printf("Simulate solid / air / water / jelly objects for games\n");
    printf("and animations, then export Blender, Python or JS code.\n");
}

/* ------------------------------------------------------------------ */
/* State presets                                                       */
/* ------------------------------------------------------------------ */

typedef struct {
    double restitution;   /* bounciness off the ground   */
    double wallBounce;
    double buoyancy;      /* upward accel for gas        */
    double stiffness;     /* spring strength (jelly)     */
    double damping;
    double cohesion;      /* water particle stickiness   */
    int    particles;
} Preset;

static Preset presetFor(int state)
{
    Preset p = {0};
    switch (state) {
        case 1: /* solid */
            p.restitution = 0.80; p.wallBounce = 0.60; p.particles = 1; break;
        case 2: /* air */
            p.restitution = 0.15; p.wallBounce = 0.50;
            p.buoyancy = 1.20;    p.particles = 16; break;
        case 3: /* water */
            p.restitution = 0.25; p.wallBounce = 0.50;
            p.cohesion = 10.0;     p.particles = 16; break;
        case 4: /* jelly */
            p.restitution = 0.35; p.wallBounce = 0.60;
            p.stiffness = 60.0;   p.damping = 0.80; p.particles = 8; break;
    }
    return p;
}

/* ------------------------------------------------------------------ */
/* Simulations                                                         */
/* ------------------------------------------------------------------ */

static void simSolid(double radius, double halfw, double halfh, int shape,
                     double rest, double wallB)
{
    double x = 0.0, y = 6.0, vx = 0.0, vy = 0.0;
    double r = (shape == 1) ? radius : (halfw > halfh ? halfw : halfh);
    for (int f = 0; f < FRAMES; f++) {
        vy -= G * DT;
        vx *= 0.995;
        x += vx * DT; y += vy * DT;
        double bottom = (shape == 1) ? r : halfh;
        double side   = (shape == 1) ? r : halfw;
        if (y - bottom < GROUND_Y) {
            y = GROUND_Y + bottom;
            vy = -vy * rest;
            vx *= 0.90;
        }
        if (x - side < WALL_L) { x = WALL_L + side; vx = -vx * wallB; }
        if (x + side > WALL_R) { x = WALL_R - side; vx = -vx * wallB; }
        fx[f][0] = x; fy[f][0] = y;
    }
}

static void simAir(Preset p, double width, double height)
{
    static double px[MAXP], py[MAXP], vx[MAXP], vy[MAXP];
    int n = p.particles; fcount = n;
    for (int i = 0; i < n; i++) {
        px[i] = -width/2 + (rand()/(double)RAND_MAX)*width;
        py[i] = 6.0 + (rand()/(double)RAND_MAX)*2.0;
        vx[i] = 0; vy[i] = 0;
    }
    for (int f = 0; f < FRAMES; f++) {
        double wind = 0.6 * sin(f * DT * 2.0);
        for (int i = 0; i < n; i++) {
            vy[i] += p.buoyancy * DT;
            vx[i] += (wind + ((rand()/(double)RAND_MAX)-0.5)*0.4) * DT;
            vy[i] += ((rand()/(double)RAND_MAX)-0.5)*0.2 * DT;
            vy[i] *= 0.998;
            px[i] += vx[i]*DT; py[i] += vy[i]*DT;
            if (py[i] < GROUND_Y) { py[i] = GROUND_Y; vy[i] = -vy[i]*p.restitution; vx[i]*=0.8; }
            if (px[i] < WALL_L) { px[i] = WALL_L; vx[i] = -vx[i]*p.wallBounce; }
            if (px[i] > WALL_R) { px[i] = WALL_R; vx[i] = -vx[i]*p.wallBounce; }
            if (py[i] > 10.0) { py[i] = 10.0; vy[i] = 0; }
            fx[f][i] = px[i]; fy[f][i] = py[i];
        }
    }
}

static void simWater(Preset p, double radius)
{
    static double px[MAXP], py[MAXP], vx[MAXP], vy[MAXP];
    int n = p.particles; fcount = n;
    for (int i = 0; i < n; i++) {
        double a = (rand()/(double)RAND_MAX)*2*3.14159;
        double rr = radius * sqrt(rand()/(double)RAND_MAX);
        px[i] = rr*cos(a); py[i] = 6.0 + rr*sin(a)*0.3;
        vx[i] = 0; vy[i] = 0;
    }
    for (int f = 0; f < FRAMES; f++) {
        for (int i = 0; i < n; i++) vy[i] -= G*DT;
        /* cohesion: pull close neighbours together */
        for (int i = 0; i < n; i++)
            for (int j = i+1; j < n; j++) {
                double dx = px[j]-px[i], dy = py[j]-py[i];
                double d = sqrt(dx*dx+dy*dy) + 1e-6;
                if (d > 1.6) continue;
                double rest = 0.45;
                double fspring = p.cohesion * (d - rest) / d;
                double fxn = dx/d*fspring, fyn = dy/d*fspring;
                vx[i] += fxn*DT*0.5; vy[i] += fyn*DT*0.5;
                vx[j] -= fxn*DT*0.5; vy[j] -= fyn*DT*0.5;
            }
        for (int i = 0; i < n; i++) {
            vx[i] *= 0.98;
            px[i] += vx[i]*DT; py[i] += vy[i]*DT;
            if (py[i] < GROUND_Y) {
                py[i] = GROUND_Y; vy[i] = -vy[i]*p.restitution;
                vx[i] *= 0.85;
                if (fabs(vy[i]) < 0.5) { vy[i] = 0; }
            }
            if (px[i] < WALL_L) { px[i] = WALL_L; vx[i] = -vx[i]*p.wallBounce; }
            if (px[i] > WALL_R) { px[i] = WALL_R; vx[i] = -vx[i]*p.wallBounce; }
            fx[f][i] = px[i]; fy[f][i] = py[i];
        }
    }
}

static void simJelly(Preset p, double radius)
{
    int n = p.particles + 1;           /* center + ring nodes */
    fcount = n;
    static double px[MAXP], py[MAXP], vx[MAXP], vy[MAXP];
    double cx = 0.0, cy = 6.0;
    for (int i = 0; i < p.particles; i++) {
        double a = i * 2*3.14159 / p.particles;
        px[i] = cx + radius*cos(a); py[i] = cy + radius*sin(a)*0.6;
        vx[i]=0; vy[i]=0;
    }
    px[p.particles] = cx; py[p.particles] = cy; vx[p.particles]=0; vy[p.particles]=0;
    double k = p.stiffness, damp = p.damping;
    for (int f = 0; f < FRAMES; f++) {
        double fcx=0, fcy=0;
        for (int i = 0; i < p.particles; i++) vy[i] -= G*DT;
        for (int i = 0; i < p.particles; i++) {
            double dx = px[p.particles]-px[i], dy = py[p.particles]-py[i];
            double d = sqrt(dx*dx+dy*dy)+1e-6;
            double f = k*(d - radius)/d;
            double fx_ = dx*f, fy_ = dy*f;
            vx[i] += fx_*DT; vy[i] += fy_*DT;
            fcx -= fx_; fcy -= fy_;
        }
        vx[p.particles] += fcx*DT*0.5;
        vy[p.particles] += fcy*DT*0.5 - G*DT;
        /* ring-to-ring springs */
        for (int i = 0; i < p.particles; i++) {
            int j = (i+1) % p.particles;
            double dx = px[j]-px[i], dy = py[j]-py[i];
            double d = sqrt(dx*dx+dy*dy)+1e-6;
            double chord = 2*radius*sin(3.14159/p.particles);
            double f = k*0.4*(d - chord)/d;
            vx[i] += dx/d*f*DT*0.5; vy[i] += dy/d*f*DT*0.5;
            vx[j] -= dx/d*f*DT*0.5; vy[j] -= dy/d*f*DT*0.5;
        }
        vx[p.particles] *= (1-damp*DT*0.5);
        vy[p.particles] *= (1-damp*DT*0.5);
        px[p.particles] += vx[p.particles]*DT; py[p.particles] += vy[p.particles]*DT;
        for (int i = 0; i < p.particles; i++) {
            px[i] += vx[i]*DT; py[i] += vy[i]*DT;
            vx[i] *= (1-damp*DT); vy[i] *= (1-damp*DT);
            if (py[i] - 0.08 < GROUND_Y) { py[i] = GROUND_Y+0.08; vy[i] = -vy[i]*p.restitution; vx[i]*=0.8; }
            if (px[i] < WALL_L+0.1) { px[i]=WALL_L+0.1; vx[i]=-vx[i]*p.wallBounce; }
            if (px[i] > WALL_R-0.1) { px[i]=WALL_R-0.1; vx[i]=-vx[i]*p.wallBounce; }
        }
        if (py[p.particles]-radius*0.3 < GROUND_Y) {
            py[p.particles] = GROUND_Y + radius*0.3; vy[p.particles] = -vy[p.particles]*p.restitution;
        }
        for (int i = 0; i < fcount; i++) { fx[f][i] = px[i]; fy[f][i] = py[i]; }
    }
}

/* ------------------------------------------------------------------ */
/* Exporters                                                           */
/* ------------------------------------------------------------------ */

static double objRadius = 0.5;   /* solid object size, for Blender    */
static int    shapeIsBox = 0;
static double solidHw = 0.5, solidHh = 0.5;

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

static void exportBlender(const char *folder)
{
    char path[256];
    snprintf(path, sizeof path, "%s/blender_animation.py", folder);
    FILE *f = fopen(path, "w");
    if (!f) { printf("  Could not open %s for writing.\n", path); return; }
    fprintf(f,
"# Physics Playground export - animation for Blender\n"
"# HOW TO USE: open Blender -> Scripting tab -> New -> paste -> Run Script\n"
"# Then press SPACE in the viewport to play the animation.\n"
"import bpy\n\n");
    fprintf(f, "POINTS_PER_FRAME = %d\nFPS = %d\n", fcount, FPS);
    fprintf(f, "STATE = '%s'\n\n", stateName);
    writeFramesPython(f);
    fprintf(f, "\nscene = bpy.context.scene\n");
    fprintf(f, "scene.frame_start = 1\nscene.frame_end = %d\n", FRAMES);
    fprintf(f, "scene.render.fps = FPS\n\n");
    fprintf(f,
"for obj in bpy.data.objects:\n"
"    if obj.name.startswith(\"HF_\"):\n"
"        bpy.data.objects.remove(obj)\n\n");
    fprintf(f,
"radius = 0.12\n"
"if STATE == 'solid':\n"
"    radius = %.3f\n\n", objRadius);
    fprintf(f,
"for p in range(POINTS_PER_FRAME):\n"
"    if STATE == 'solid' and BOX_SHAPE:\n"
"        bpy.ops.mesh.primitive_cube_add(size=1, location=(0, 0, 0))\n"
"    else:\n"
"        bpy.ops.mesh.primitive_uv_sphere_add(radius=radius, location=(0, 0, 0))\n"
"    obj = bpy.context.active_object\n"
"    if STATE == 'solid' and BOX_SHAPE:\n"
"        obj.dimensions = (%.3f, %.3f, %.3f)\n"
"    obj.name = \"HF_pt_%%02d\" %% p\n"
"    for f, pts in enumerate(FRAMES):\n"
"        x, y = pts[p][0], pts[p][1]\n"
"        obj.location = (x, 0.0, y)\n"
"        obj.keyframe_insert(data_path=\"location\", frame=f + 1)\n",
        solidHw*2, solidHh*2, solidHh*2);
    fclose(f);
    printf("  Saved: %s\n", path);
}

static void exportPython(const char *folder)
{
    char path[256];
    snprintf(path, sizeof path, "%s/animation_python.py", folder);
    FILE *f = fopen(path, "w");
    if (!f) { printf("  Could not open %s for writing.\n", path); return; }
    fprintf(f,
"# Physics Playground export - Python animation (tkinter, no installs)\n"
"# Run with:  python animation_python.py\n"
"import tkinter as tk\n\n");
    fprintf(f, "POINTS_PER_FRAME = %d\nFPS = %d\nSTATE = '%s'\nBOX_SHAPE = %d\n",
            fcount, FPS, stateName, shapeIsBox);
    writeFramesPython(f);
    fprintf(f,
"\nW, H = 800, 600\n"
"root = tk.Tk()\n"
"root.title('Physics Playground - %%s' %% STATE)\n"
"canvas = tk.Canvas(root, width=W, height=H, bg='black')\n"
"canvas.pack()\n"
"ground = canvas.create_line(40, H-40, W-40, H-40, fill='gray40', width=3)\n"
"dots = [canvas.create_oval(0,0,0,0, fill='cyan', outline='') for _ in range(POINTS_PER_FRAME)]\n"
"label = canvas.create_text(W//2, 20, text='', fill='white')\n\n"
"def world(p):\n"
"    x, y = p\n"
"    return 400 + x*45, H-40 - y*52\n\n"
"idx = [0]\n"
"def step():\n"
"    pts = FRAMES[idx[0]]\n"
"    for i, d in enumerate(dots):\n"
"        px, py = world(pts[i])\n"
"        canvas.coords(d, px-6, py-6, px+6, py+6)\n"
"    canvas.itemconfig(label, text='frame %%d / %%d' %% (idx[0]+1, len(FRAMES)))\n"
"    idx[0] += 1\n"
"    if idx[0] >= len(FRAMES):\n"
"        idx[0] = 0\n"
"    root.after(1000//FPS, step)\n"
"step()\n"
"root.mainloop()\n");
    fclose(f);
    printf("  Saved: %s\n", path);
}

static void exportJS(const char *folder)
{
    char path[256];
    snprintf(path, sizeof path, "%s/animation_js.html", folder);
    FILE *f = fopen(path, "w");
    if (!f) { printf("  Could not open %s for writing.\n", path); return; }
    fprintf(f, "<!DOCTYPE html><html><head><meta charset='utf-8'>");
    fprintf(f, "<title>Physics Playground</title>");
    fprintf(f, "<style>body{margin:0;background:#111;color:#eee;font-family:sans-serif}");
    fprintf(f, "canvas{display:block;margin:40px auto;background:#000}</style></head><body>\n");
    fprintf(f, "<canvas id='c' width='800' height='600'></canvas>\n<script>\n");
    fprintf(f, "const POINTS_PER_FRAME = %d;\nconst FPS = %d;\nconst STATE = '%s';\n", fcount, FPS, stateName);
    fprintf(f, "const FRAMES = [\n");
    for (int fr = 0; fr < FRAMES; fr++) {
        fprintf(f, "  [");
        for (int i = 0; i < fcount; i++)
            fprintf(f, "[%.3f, %.3f]%s", fx[fr][i], fy[fr][i],
                    (i + 1 < fcount) ? ", " : "");
        fprintf(f, "]%s\n", (fr + 1 < FRAMES) ? "," : "");
    }
    fprintf(f,
"];\n"
"const cv = document.getElementById('c');\n"
"const ctx = cv.getContext('2d');\n"
"function world(p){ return [400 + p[0]*45, cv.height-40 - p[1]*52]; }\n"
"let idx = 0;\n"
"function frame(){\n"
"  ctx.fillStyle = '#000'; ctx.fillRect(0,0,cv.width,cv.height);\n"
"  ctx.strokeStyle = '#444'; ctx.lineWidth = 3;\n"
"  ctx.beginPath(); ctx.moveTo(40, cv.height-40); ctx.lineTo(cv.width-40, cv.height-40); ctx.stroke();\n"
"  const pts = FRAMES[idx];\n"
"  for (let i = 0; i < POINTS_PER_FRAME; i++){\n"
"    const [px,py] = world(pts[i]);\n"
"    ctx.fillStyle = STATE==='solid'?'#ff6b6b': STATE==='air'?'#6bd0ff': STATE==='water'?'#4dd2c5':'#ff9ff3';\n"
"    ctx.beginPath(); ctx.arc(px,py,6,0,Math.PI*2); ctx.fill();\n"
"  }\n"
"  ctx.fillStyle = '#eee'; ctx.fillText('frame '+(idx+1)+' / '+FRAMES.length, 20, 30);\n"
"  idx++; if (idx >= FRAMES.length) idx = 0;\n"
"  setTimeout(frame, 1000/FPS);\n"
"}\nframe();\n</script></body></html>\n");
    fclose(f);
    printf("  Saved: %s\n", path);
}

/* ------------------------------------------------------------------ */
/* Wizard                                                              */
/* ------------------------------------------------------------------ */

static const char *stateDesc(int s)
{
    switch (s) {
        case 1: return "Solid (rigid) - hard object that bounces";
        case 2: return "Air (gas) - light puff that rises and spreads";
        case 3: return "Water (liquid) - drops that splash and clump";
        default: return "Semisolid (jelly) - soft blob that wobbles and squashes";
    }
}

int main(void)
{
    srand((unsigned)time(NULL));
    banner();

    for (;;) {
        const char *mainOpts[] = { "Start new simulation", "How it works", "Exit" };
        int m = menu("MAIN MENU", mainOpts, 3, NULL);
        if (m == 3) { printf("Bye!\n"); return 0; }
        if (m == 2) {
            printf("\nHOW IT WORKS\n");
            printf("1. Choose the object state: solid, air, water or jelly.\n");
            printf("2. Give its structure and dimensions (defaults in brackets).\n");
            printf("3. The app simulates 4 seconds of physics (240 frames).\n");
            printf("4. Export the result as a Blender script, Python code or\n");
            printf("   JavaScript code - open it and watch the animation.\n");
            printf("\nPress Enter to continue.");
            clearBuf(); getchar(); clearBuf();
            continue;
        }

        /* ---- step 1: state ---- */
        const char *stOpts[] = {
            "Solid (rigid) - hard object, bounces",
            "Air (gas) - light puff, rises and spreads",
            "Water (liquid) - drops splash and clump",
            "Semisolid (jelly) - soft blob wobbles and squashes"
        };
        int st = menu("STEP 1 - What is your object?", stOpts, 4, NULL);
        switch (st) {
            case 1: strcpy(stateName, "solid");   break;
            case 2: strcpy(stateName, "air");     break;
            case 3: strcpy(stateName, "water");   break;
            default: strcpy(stateName, "jelly");  break;
        }
        stateId = st;
        printf("  You picked: %s\n", stateDesc(st));

        Preset p = presetFor(st);
        fcount = (st == 1) ? 1 : p.particles;
        if (st == 4) fcount = p.particles + 1;

        /* ---- step 2: structure + dimensions ---- */
        double radius = 0.5, width = 2.0, height = 2.0, mass = 1.0;
        shapeIsBox = 0; objRadius = 0.5; solidHw = 0.5; solidHh = 0.5;

        printf("\nSTEP 2 - Structure and dimensions (units: metres)\n");
        if (st == 1) {
            const char *sh[] = { "Sphere (ball)", "Box (block)" };
            int shc = menu("Shape", sh, 2, NULL);
            shapeIsBox = (shc == 2);
            if (shc == 1) {
                radius = askDouble("Sphere radius", 0.5);
                objRadius = radius;
                mass = askDouble("Mass in kg", 1.0);
                printf("  Sphere radius %.2f m, mass %.2f kg\n", radius, mass);
            } else {
                width  = askDouble("Width", 1.0);
                height = askDouble("Height", 1.0);
                solidHw = width/2; solidHh = height/2;
                objRadius = (solidHw > solidHh ? solidHw : solidHh);
                mass = askDouble("Mass in kg", 1.0);
                printf("  Box %.2f x %.2f m, mass %.2f kg\n", width, height, mass);
            }
        } else if (st == 2) {
            width  = askDouble("Cloud width", 3.0);
            height = askDouble("Cloud height", 3.0);
            p.particles = askInt("Number of particles", 16);
            if (p.particles > MAXP) p.particles = MAXP;
            fcount = p.particles;
            printf("  Air cloud %.2f x %.2f m, %d particles\n", width, height, p.particles);
        } else if (st == 3) {
            radius = askDouble("Droplet radius", 0.8);
            p.particles = askInt("Number of drops", 16);
            if (p.particles > MAXP) p.particles = MAXP;
            fcount = p.particles;
            printf("  Water droplet radius %.2f m, %d drops\n", radius, p.particles);
        } else {
            radius = askDouble("Blob radius", 0.7);
            p.particles = askInt("Ring nodes", 8);
            if (p.particles > MAXP - 1) p.particles = MAXP - 1;
            fcount = p.particles + 1;
            printf("  Jelly blob radius %.2f m, %d nodes\n", radius, p.particles);
        }

        /* ---- step 3: simulate ---- */
        printf("\nSTEP 3 - Simulating %d frames (4 seconds)...\n", FRAMES);
        if (st == 1) simSolid(radius, solidHw, solidHh, shapeIsBox ? 2 : 1,
                              p.restitution, p.wallBounce);
        else if (st == 2) simAir(p, width, height);
        else if (st == 3) simWater(p, radius);
        else simJelly(p, radius);
        printf("  Done.\n");

        /* ---- step 4: export ---- */
        _mkdir("exports");
        const char *exOpts[] = {
            "Animation for Blender (Blender script)",
            "Python animation code",
            "JavaScript animation code (HTML)",
            "All three"
        };
        int ex = menu("STEP 4 - How do you want your result?", exOpts, 4, NULL);
        if (ex == 1 || ex == 4) exportBlender("exports");
        if (ex == 2 || ex == 4) exportPython("exports");
        if (ex == 3 || ex == 4) exportJS("exports");
        printf("\nFiles are in the exports/ folder.\n");
    }
}



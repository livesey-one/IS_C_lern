
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include <math.h>
#include <stdlib.h>

#define FISH_COUNT 10
#define MAX_BUBBLES 120
#define PI 3.14159265358979323846
#define WORLD_LEFT (-10.0f)
#define WORLD_RIGHT (10.0f)
#define WORLD_BOTTOM (-6.0f)
#define WORLD_TOP (6.0f)

typedef struct {
  float x, y;
  float vx, vy;
  float r, g, b;
  float phase;
  float bubble_clock;
} Fish;

typedef struct {
  float x, y;
  float radius;
  float speed;
  float drift;
  int active;
} Bubble;

static Fish fishes[FISH_COUNT];
static Bubble bubbles[MAX_BUBBLES];
static int paused = 0;

static int window_width = 1000, window_height = 650;
static float elapsed_time = 0.0f;

/* Рисует круг из треугольников. */
static void circle(float x, float y, float radius, int segments) {
  glBegin(GL_TRIANGLE_FAN);
  glVertex2f(x, y);
  for (int i = 0; i <= segments; ++i) {
    float a = 2.0f * (float)PI * (float)i / (float)segments;
    glVertex2f(x + cosf(a) * radius, y + sinf(a) * radius);
  }
  glEnd();
}

/* Рисует отрезок. */
static void line(float x1, float y1, float x2, float y2) {
  glBegin(GL_LINES);
  glVertex2f(x1, y1);
  glVertex2f(x2, y2);
  glEnd();
}

/* Выводит текст в окне. */
static void draw_text(float x, float y, const char *text) {
  glRasterPos2f(x, y);
  for (const char *p = text; *p; ++p)
    glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *p);
}

/* Рисует фон, стенки, дно и растения. */
static void draw_aquarium(void) {
  glColor3f(0.035f, 0.22f, 0.34f);
  glBegin(GL_QUADS);
  glVertex2f(WORLD_LEFT, WORLD_BOTTOM);
  glVertex2f(WORLD_RIGHT, WORLD_BOTTOM);
  glVertex2f(WORLD_RIGHT, WORLD_TOP);
  glVertex2f(WORLD_LEFT, WORLD_TOP);
  glEnd();
  glColor3f(0.16f, 0.67f, 0.82f);
  glLineWidth(3.0f);
  glBegin(GL_LINE_LOOP);
  glVertex2f(WORLD_LEFT, WORLD_BOTTOM);
  glVertex2f(WORLD_RIGHT, WORLD_BOTTOM);
  glVertex2f(WORLD_RIGHT, WORLD_TOP);
  glVertex2f(WORLD_LEFT, WORLD_TOP);
  glEnd();
  glLineWidth(1.0f);
  glColor3f(0.72f, 0.57f, 0.29f);
  glBegin(GL_QUADS);
  glVertex2f(-9.9f, -5.9f);
  glVertex2f(9.9f, -5.9f);
  glVertex2f(9.9f, -5.35f);
  glVertex2f(-9.9f, -5.35f);
  glEnd();
  glColor3f(0.12f, 0.63f, 0.34f);
  glLineWidth(4.0f);
  for (int plant = 0; plant < 5; ++plant) {
    float x = -8.7f + plant * 4.25f;
    for (int leaf = 0; leaf < 4; ++leaf) {
      float y = -5.3f + leaf * 0.55f;
      line(x, y, x + ((leaf % 2) ? 0.55f : -0.48f), y + 0.65f);
    }
  }
  glLineWidth(1.0f);
}

/* Рисует рыбу в её текущей позиции. */
static void draw_fish(const Fish *f) {
  float direction = (f->vx >= 0.0f) ? 1.0f : -1.0f;
  float tail_swing = 0.12f * sinf(f->phase * 5.0f);
  glPushMatrix();
  glTranslatef(f->x, f->y + 0.06f * sinf(f->phase * 2.0f), 0.0f);
  glScalef(direction, 1.0f, 1.0f);
  glColor3f(f->r, f->g, f->b);
  circle(0.0f, 0.0f, 0.58f, 32);
  glBegin(GL_TRIANGLES);
  glVertex2f(-0.42f, 0.0f);
  glVertex2f(-0.95f, 0.36f + tail_swing);
  glVertex2f(-0.95f, -0.36f + tail_swing);
  glEnd();
  glColor3f(f->r * 0.78f, f->g * 0.78f, f->b * 0.78f);
  glBegin(GL_TRIANGLES);
  glVertex2f(-0.25f, 0.43f);
  glVertex2f(0.18f, 0.43f);
  glVertex2f(0.0f, 0.78f);
  glVertex2f(-0.12f, -0.08f);
  glVertex2f(0.30f, -0.12f);
  glVertex2f(0.05f, -0.38f);
  glEnd();
  glColor3f(0.05f, 0.08f, 0.12f);
  circle(0.34f, 0.17f, 0.075f, 16);
  glColor3f(1.0f, 1.0f, 1.0f);
  circle(0.36f, 0.20f, 0.023f, 10);
  glColor3f(0.25f, 0.18f, 0.12f);
  line(0.19f, 0.28f, 0.12f, -0.20f);
  glPopMatrix();
}

/* Рисует активные пузыри. */
static void draw_bubbles(void) {
  for (int i = 0; i < MAX_BUBBLES; ++i)
    if (bubbles[i].active) {
      const Bubble *b = &bubbles[i];
      glColor4f(0.72f, 0.94f, 1.0f, 0.75f);
      glBegin(GL_LINE_LOOP);
      for (int k = 0; k < 20; ++k) {
        float a = 2.0f * (float)PI * k / 20.0f;
        glVertex2f(b->x + cosf(a) * b->radius, b->y + sinf(a) * b->radius);
      }
      glEnd();
      glColor3f(0.95f, 1.0f, 1.0f);
      circle(b->x - b->radius * 0.3f, b->y + b->radius * 0.35f,
             b->radius * 0.16f, 8);
    }
}

/* Создаёт пузырь в первом свободном месте массива. */
static void spawn_bubble(const Fish *f) {
  for (int i = 0; i < MAX_BUBBLES; ++i)
    if (!bubbles[i].active) {
      bubbles[i].active = 1;
      bubbles[i].x = f->x - ((f->vx >= 0.0f) ? 0.48f : -0.48f);
      bubbles[i].y = f->y + 0.08f;

      bubbles[i].radius = 0.07f + 0.035f * (float)(rand() % 5);
      bubbles[i].speed = 0.8f + 0.25f * (float)(rand() % 5);
      bubbles[i].drift = ((rand() % 100) / 100.0f - 0.5f) * 0.28f;
      break;
    }
}

/* Обновляет координаты рыб и пузырей за промежуток dt. */
static void update(float dt) {
  elapsed_time += dt;
  for (int i = 0; i < FISH_COUNT; ++i) {
    Fish *f = &fishes[i];
    f->phase += dt;
    f->bubble_clock += dt;
    f->x += f->vx * dt;
    f->y += f->vy * dt + 0.10f * sinf(f->phase * 1.7f) * dt;

    if (f->x > 8.9f) {
      f->x = 8.9f;
      f->vx = -fabsf(f->vx);
    }
    if (f->x < -8.9f) {
      f->x = -8.9f;
      f->vx = fabsf(f->vx);
    }
    if (f->y > 4.7f) {
      f->y = 4.7f;
      f->vy = -fabsf(f->vy);
    }
    if (f->y < -4.65f) {
      f->y = -4.65f;
      f->vy = fabsf(f->vy);
    }
    if (f->bubble_clock >= 0.75f + 0.2f * (i % 3)) {
      f->bubble_clock = 0.0f;
      spawn_bubble(f);
    }
  }
  for (int i = 0; i < MAX_BUBBLES; ++i)
    if (bubbles[i].active) {
      Bubble *b = &bubbles[i];
      b->y += b->speed * dt;
      b->x += (b->drift + 0.10f * sinf(elapsed_time * 2.0f + i)) * dt;
      if (b->y > WORLD_TOP - 0.15f)
        b->active = 0;
    }
}

/* GLUT вызывает функцию для отрисовки кадра. */
static void display(void) {
  glClear(GL_COLOR_BUFFER_BIT);
  draw_aquarium();
  draw_bubbles();
  for (int i = 0; i < FISH_COUNT; ++i)
    draw_fish(&fishes[i]);
  glColor3f(0.88f, 0.96f, 1.0f);
  draw_text(-9.5f, 5.35f,
            paused ? "PAUSE  |  SPACE - resume  |  ESC - quit"
                   : "SPACE - pause  |  ESC - quit");
  glutSwapBuffers();
}

/* GLUT вызывает таймер примерно каждые 16 миллисекунд. */
static void timer(int value) {
  (void)value;
  static int previous_ms = 0;
  int now_ms = glutGet(GLUT_ELAPSED_TIME);
  float dt = (previous_ms == 0) ? 0.016f : (now_ms - previous_ms) / 1000.0f;
  previous_ms = now_ms;
  if (dt > 0.05f)
    dt = 0.05f;
  if (!paused)
    update(dt);
  glutPostRedisplay();
  glutTimerFunc(16, timer, 0);
}

/* Перестраивает проекцию при изменении размеров окна. */
static void reshape(int width, int height) {
  window_width = width;
  window_height = height;
  glViewport(0, 0, width, height);
  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  float aspect = (height > 0) ? (float)width / (float)height : 1.0f;
  if (aspect > 20.0f / 12.0f) {
    float half_width = 6.0f * aspect;
    gluOrtho2D(-half_width, half_width, -6.0, 6.0);
  } else {
    float half_height = 10.0f / aspect;
    gluOrtho2D(-10.0, 10.0, -half_height, half_height);
  }
  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();
}

/* Пробел ставит анимацию на паузу, Esc закрывает программу. */
static void keyboard(unsigned char key, int x, int y) {
  (void)x;
  (void)y;
  if (key == 27)
    exit(EXIT_SUCCESS);
  if (key == ' ')
    paused = !paused;
}

/* Задаёт начальные параметры рыб и OpenGL. */
static void initialize(void) {
  const float colors[4][3] = {{1.0f, 0.43f, 0.18f},
                              {0.98f, 0.78f, 0.18f},
                              {0.40f, 0.88f, 0.62f},
                              {0.78f, 0.48f, 0.96f}};
  for (int i = 0; i < FISH_COUNT; ++i) {
    fishes[i].x = -6.5f + i * 4.1f;
    fishes[i].y = -2.8f + (i % 2) * 3.4f;
    fishes[i].vx = (i % 2 == 0) ? 1.0f + 0.15f * i : -1.0f - 0.12f * i;
    fishes[i].vy = 0.10f * ((i % 3) - 1);
    int color = i % 4;
    fishes[i].r = colors[color][0];
    fishes[i].g = colors[color][1];
    fishes[i].b = colors[color][2];
    fishes[i].phase = (float)i;
    fishes[i].bubble_clock = i * 0.17f;
  }
  glClearColor(0.015f, 0.06f, 0.11f, 1.0f);
  glDisable(GL_DEPTH_TEST);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

/* Создаёт окно и запускает цикл обработки событий GLUT. */
int main(int argc, char **argv) {
  glutInit(&argc, argv);
  glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
  glutInitWindowSize(window_width, window_height);
  glutCreateWindow("Fish in Aquarium — C / GLUT");
  initialize();
  glutDisplayFunc(display);
  glutReshapeFunc(reshape);
  glutKeyboardFunc(keyboard);
  glutTimerFunc(16, timer, 0);
  glutMainLoop();
  return EXIT_SUCCESS;
}

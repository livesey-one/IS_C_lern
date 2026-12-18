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
  // Поля координат объекта по горизонтали и вертикали.
  float x, y;
  // Поля скорости движения объекта по двум осям.
  float vx, vy;
  // Три компонента цвета RGB.
  float r, g, b;
  // Фаза колебания хвоста и тела рыбы.
  float phase;
  // Счётчик времени до выпуска следующего пузыря.
  float bubble_clock;
} Fish;

typedef struct {
  // Поля координат объекта по горизонтали и вертикали.
  float x, y;
  // Радиус пузырька.
  float radius;
  // Скорость подъёма пузырька.
  float speed;
  // Горизонтальное смещение пузырька.
  float drift;
  // Флаг активности пузырька: 1 — отображается, 0 — свободен.
  int active;
} Bubble;

// массив состояний рыб.
static Fish fishes[FISH_COUNT];
// пул пузырьков.
static Bubble bubbles[MAX_BUBBLES];
// состояние паузы анимации.
static int paused = 0;

// Начальный размер окна программы.
static int window_width = 1000, window_height = 650;
// Общее прошедшее время для движения пузырьков.
static float elapsed_time = 0.0f;

// Рисует круг из треугольников.
static void circle(float x, float y, float radius, int segments) {
  // OpenGL-примитива указанного типа.
  glBegin(GL_TRIANGLE_FAN);
  // координаты вершины геометрии.
  glVertex2f(x, y);
  // Цикл строит точки окружности по углам от 0 до 2π.
  for (int i = 0; i <= segments; ++i) {
    // вызов функции для подготовки/обновления сцены.
    float a = 2.0f * (float)PI * (float)i / (float)segments;
    // координаты вершины геометрии.
    glVertex2f(x + cosf(a) * radius, y + sinf(a) * radius);
  }
  // передача вершин примитива.
  glEnd();
}

// Рисует отрезок.
static void line(float x1, float y1, float x2, float y2) {
  glBegin(GL_LINES);
  glVertex2f(x1, y1);
  glVertex2f(x2, y2);
  glEnd();
}

// текст в окне
static void draw_text(float x, float y, const char *text) {
  glRasterPos2f(x, y);
  for (const char *p = text; *p; ++p)
    // Рисует символ экранной строки.
    glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *p);
}

/*  фон, дно. */
static void draw_aquarium(void) {
  // Задаём цвет следующего рисуемого объекта.
  glColor3f(0.035f, 0.22f, 0.34f);
  glBegin(GL_QUADS);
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
  // Задаём толщину линий.
  glLineWidth(4.0f);
  glLineWidth(1.0f);
  // Завершаем текущий блок или функцию.
}

// ––––––––––––––––РЫБКИ––––––––––––––––
static void draw_fish(const Fish *f) {
  float direction = (f->vx >= 0.0f) ? 1.0f : -1.0f;
  // Вычисляем колебание,направление движения.(основа рыбки)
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
  // Плавники
  glColor3f(f->r * 0.78f, f->g * 0.78f, f->b * 0.78f);
  glBegin(GL_TRIANGLES);
  glVertex2f(-0.25f, 0.43f);
  glVertex2f(0.18f, 0.43f);
  glVertex2f(0.0f, 0.78f);
  glVertex2f(-0.12f, -0.08f);
  glVertex2f(0.30f, -0.12f);
  glVertex2f(0.05f, -0.38f);
  glEnd();
  // Глаза
  glColor3f(0.05f, 0.08f, 0.12f);
  circle(0.34f, 0.17f, 0.075f, 16);
  glColor3f(1.0f, 1.0f, 1.0f);
  circle(0.36f, 0.20f, 0.023f, 10);
  glPopMatrix();
}

// Пузыри
static void draw_bubbles(void) {
  for (int i = 0; i < MAX_BUBBLES; ++i)
    if (bubbles[i].active) {
      const Bubble *b = &bubbles[i];
      glColor4f(0.72f, 0.94f, 1.0f, 0.75f); // цвет пузыря
      glBegin(GL_LINE_LOOP);
      for (int k = 0; k < 20; ++k) { // рисуем пузырь
        float a = 2.0f * (float)PI * k / 20.0f;
        glVertex2f(b->x + cosf(a) * b->radius, b->y + sinf(a) * b->radius);
      }
      glEnd();
      glColor3f(0.95f, 1.0f, 1.0f);
      circle(b->x - b->radius * 0.25f, b->y + b->radius * 0.35f,
             b->radius * 0.16f, 8);
    }
}

// Создание пузырика в первом свободном месте
static void spawn_bubble(const Fish *f) {
  // Ищем первый свободный слот в пуле пузырьков.
  for (int i = 0; i < MAX_BUBBLES; ++i)
    if (!bubbles[i].active) {
      bubbles[i].active = 1;
      // поле состояния пузырька.
      bubbles[i].x = f->x - ((f->vx >= 0.0f) ? 0.5f : -0.5f);
      // поле состояния пузырька.
      bubbles[i].y = f->y + 0.1f;

      // Получаем рандомное значение
      bubbles[i].radius = 0.07f + 0.035f * (float)(rand() % 5);
      // Получаем рандомное значение
      bubbles[i].speed = 0.6f + 0.5f * (float)(rand() % 5);
      // Получаем рандомное значение
      bubbles[i].drift = ((rand() % 100) / 100.0f - 0.5f) * 0.27f;
      // Получаем рандомное значение
      break;
    }
}

//  Обновление координаты рыб и пузырей за dt
static void update(float dt) {
  elapsed_time += dt;
  for (int i = 0; i < FISH_COUNT; ++i) {
    // состояния рыбы.
    Fish *f = &fishes[i];
    f->phase += dt;
    f->bubble_clock += dt;
    f->x += f->vx * dt;
    f->y += f->vy * dt + 0.10f * sinf(f->phase * 1.7f) * dt; // качание рыбы

    // не даем рыбки убежать за границы экрана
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
    if (f->bubble_clock >=
        0.75f + 0.2f * (i % 3)) { // не пора ли выпистить новый пузырек
      f->bubble_clock = 0.0f;
      spawn_bubble(f);
    }
  }
  // двигаем пузырьки
  for (int i = 0; i < MAX_BUBBLES; ++i)
    if (bubbles[i].active) { // активен ли он
      Bubble *b = &bubbles[i];
      b->y += b->speed * dt; // двигаем вверх
      b->x += (b->drift + 0.10f * sinf(elapsed_time * 2.0f + i)) *
              dt;                   // что бы он качался
      if (b->y > WORLD_TOP - 0.15f) // если почти верх
        b->active = 0;              // лопаем
    }
}

// отрисовка кадра
static void display(void) {
  // чистим буфер
  glClear(GL_COLOR_BUFFER_BIT);
  draw_aquarium(); // рисуем аквариум
  draw_bubbles();  // пузырики
  // Перебираем рыб и рисуем каждую.
  for (int i = 0; i < FISH_COUNT; ++i)
    draw_fish(&fishes[i]);
  // Задаём цвет рыбки
  glColor3f(0.88f, 0.96f, 1.0f);
  draw_text(-9.5f, 5.35f,
            paused ? "PAUSE  |  SPACE - resume  |  ESC - quit"
                   : "SPACE - pause  |  ESC - quit");
  glutSwapBuffers(); // меняем местами скрытый буфер на видимыйЫ
}

static void timer(int value) {
  static int previous_ms = 0;
  int now_ms = glutGet(GLUT_ELAPSED_TIME);
  float dt = (previous_ms == 0) ? 0.016f : (now_ms - previous_ms) / 1000.0f;
  previous_ms = now_ms; // запоминаем время для след расчетов
  if (dt > 0.05f)
    dt = 0.05f; // мин 20фпс
  if (!paused)  // проверка нажатие паузы
    update(dt);
  glutPostRedisplay();         // надо перерисовать
  glutTimerFunc(16, timer, 0); // перезапус таймера
}

static void reshape(int width, int height) {
  window_width = width;            // ширина окна
  window_height = height;          // высота окна
  glViewport(0, 0, width, height); // растягиваем область ввода
  glMatrixMode(GL_PROJECTION);     // переключаемся на матрицу настроки камеры
  glLoadIdentity();                // сброс матрицы
  float aspect = (height > 0) ? (float)width / (float)height
                              : 1.0f; // соотношение сторон экрана
  if (aspect > 20.0f / 12.0f) {
    float half_width = 6.0f * aspect; // если шире или == 16/9
    gluOrtho2D(-half_width, half_width, -6.0,
               6.0); // фикс высоту 6, растягиваем ширину
  } else {
    float half_height = 10.0f / aspect;
    gluOrtho2D(-10.0, 10.0, -half_height,
               half_height); // фикс ширину 10, растягиваем высоту
  }
  glMatrixMode(GL_MODELVIEW); // возращаем матрицу в которой будут рыби и пузыри
  glLoadIdentity();           // сброс в ед матрицу
}

static void keyboard(unsigned char key, int x, int y) {
  if (key == 27)        // esc
    exit(EXIT_SUCCESS); // выходим
  if (key == ' ')       // пробел
    paused = !paused;   // то ставим на паузу
}

// нач параметры рыб т opengl
static void initialize(void) {
  const float colors[4][3] = {{1.0f, 0.43f, 0.18f},
                              {0.98f, 0.78f, 0.18f},
                              {0.40f, 0.88f, 0.62f},
                              {0.78f, 0.48f, 0.96f}}; // цвета рыб
  for (int i = 0; i < FISH_COUNT; ++i) {              // перебираем i
    fishes[i].x = -6.5f + i * 4.1f;       // расставляем по гризонтали
    fishes[i].y = -2.8f + (i % 2) * 3.4f; // в шахматном порядке по верт
    fishes[i].vx = (i % 2 == 0) ? 1.0f + 0.15f * i
                                : -1.0f - 0.12f * i; // чет вправо нечет -влево
    fishes[i].vy =
        0.10f * ((i % 3) - 1); // немного разнообразие движение по верт
    int color = i % 4;         // по кругу выбираем индекс палитры
    fishes[i].r = colors[color][0];
    fishes[i].g = colors[color][1];
    fishes[i].b = colors[color][2];

    fishes[i].phase = (float)i; // сдвиг фазы коллебаний
    fishes[i].bubble_clock =
        i * 0.17f; // меняем время первого пузырьки что бы не было синхронно
  }
  glClearColor(0.015f, 0.06f, 0.11f, 1.0f);          // вода
  glDisable(GL_DEPTH_TEST);                          // убираем глубину
  glEnable(GL_BLEND);                                // прозрачность
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); // итоговый цвет
}

// создание окна и запуск обработки
int main(int argc, char **argv) {
  glutInit(&argc, argv);
  glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB); //
  glutInitWindowSize(window_width, window_height);
  glutCreateWindow("Fish "); // окно с заголовком
  initialize();              // запускаем нужные функции
  glutDisplayFunc(display);
  glutReshapeFunc(reshape);
  glutKeyboardFunc(keyboard);
  glutTimerFunc(16, timer, 0);
  glutMainLoop(); // беск цикл обрабоки глут
  return EXIT_SUCCESS;
}

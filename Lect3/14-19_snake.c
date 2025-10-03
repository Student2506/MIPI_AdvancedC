#include <inttypes.h>
#include <ncurses/ncurses.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define MIN_Y 2
enum { LEFT = 1, UP, RIGHT, DOWN, GAME_OVER, STOP_GAME = KEY_F(10) };
enum { MAX_TAIL_SIZE = 100, START_TAIL_SIZE = 3, MAX_FOOD_SIZE = 20, FOOD_EXPIRE_SECONDS = 10 };

// #define DEBUG 1
#define DELAY 100

// Здесь храним коды управления змейкой
struct control_buttons {
  int down;
  int up;
  int left;
  int right;
} control_buttons;

struct control_buttons default_controls = {KEY_DOWN, KEY_UP, KEY_LEFT, KEY_RIGHT};

/*
 Голова змейки содержит в себе
 x,y - координаты текущей позиции
 direction - направление движения
 tsize - размер хвоста
 *tail -  ссылка на хвост
 */
typedef struct snake_t {
  int x;
  int y;
  int direction;
  size_t tsize;
  struct tail_t *tail;
  struct control_buttons controls;
} snake_t;

/*
 Хвост это массив состоящий из координат x,y
 */
typedef struct tail_t {
  int x;
  int y;
} tail_t;

void initTail(struct tail_t t[], size_t size) {
  struct tail_t init_t = {0, 0};
  for (size_t i = 0; i < size; i++) {
    t[i] = init_t;
  }
}
void initHead(struct snake_t *head, int x, int y) {
  head->x = x;
  head->y = y;
  head->direction = RIGHT;
}

void initSnake(snake_t *head, size_t size, int x, int y) {
  tail_t *tail = (tail_t *)malloc(MAX_TAIL_SIZE * sizeof(tail_t));
  initTail(tail, MAX_TAIL_SIZE);
  initHead(head, x, y);
  head->tail = tail; // прикрепляем к голове хвост
  head->tsize = size + 1;
  head->controls = default_controls;
}

/*
 Движение головы с учетом текущего направления движения
 */
void go(struct snake_t *head, bool *out_of_bounds) {
  char ch = '@';
  int max_x = 0, max_y = 0;
  getmaxyx(stdscr, max_y, max_x);  // macro - размер терминала
  mvprintw(head->y, head->x, " "); // очищаем один символ
  switch (head->direction) {
  case LEFT:
    // if (head->x <= 0) // Циклическое движение, чтобы не
    //                   // уходить за пределы экрана
    //   head->x = max_x;
    mvprintw(head->y, --(head->x), "%c", ch);
    if (head->x < 0)
      *out_of_bounds = TRUE;
    break;
  case RIGHT:
    mvprintw(head->y, ++(head->x), "%c", ch);
    if (head->x > max_x)
      *out_of_bounds = TRUE;
    break;
  case UP:
    mvprintw(--(head->y), head->x, "%c", ch);
    if (head->y < 0)
      *out_of_bounds = TRUE;
    break;
  case DOWN:
    mvprintw(++(head->y), head->x, "%c", ch);
    if (head->y > max_y)
      *out_of_bounds = TRUE;
    break;
  default:
    break;
  }
  refresh();
}

void changeDirection(struct snake_t *snake, const int32_t key) {
  if (key == snake->controls.down)
    snake->direction = DOWN;
  else if (key == snake->controls.up)
    snake->direction = UP;
  else if (key == snake->controls.right)
    snake->direction = RIGHT;
  else if (key == snake->controls.left)
    snake->direction = LEFT;
}

/*
 Движение хвоста с учетом движения головы
 */
void goTail(struct snake_t *head) {
  char ch = '*';
  mvprintw(head->tail[head->tsize - 1].y, head->tail[head->tsize - 1].x, " ");
  for (size_t i = head->tsize - 1; i > 0; i--) {
    head->tail[i] = head->tail[i - 1];
    if (head->tail[i].y || head->tail[i].x)
      mvprintw(head->tail[i].y, head->tail[i].x, "%c", ch);
  }
  head->tail[0].x = head->x;
  head->tail[0].y = head->y;
}

bool checkIntersection(struct snake_t *head) {
#ifdef DEBUG
  printf("HEAD X: %d, Y: %d\n", head->x, head->y);
  for (size_t i = 0; i < head->tsize; i++)
    printf("TAIL: %d %d\n", head->tail[i].x, head->tail[i].y);
#endif
  for (size_t i = 3; i < head->tsize; i++) {
    if (head->x == head->tail[i].x && head->y == head->tail[i].y) {
      printf("Game Over!");
      return TRUE;
    }
  }
  return FALSE;
}

void printCoords(snake_t *snake) {
  const int ROW_SIZE = 12;
  int max_x = 0, max_y = 0;
  getmaxyx(stdscr, max_y, max_x);
  for (int size = 0; size < ROW_SIZE; size++) {
    mvprintw(max_y - 1, max_x - size, " ");
  }
  mvprintw(max_y - 1, max_x - ROW_SIZE, "X: %d, Y: %d", snake->x, snake->y);
}

int main() {
  snake_t *snake = (snake_t *)malloc(sizeof(snake_t));
  initSnake(snake, START_TAIL_SIZE, 10, 10);
  initscr();
  keypad(stdscr, TRUE); // Включаем F1, F2, стрелки и т.д.
  raw();                // Откдючаем line buffering
  noecho();             // Отключаем echo() режим при вызове getch
  curs_set(FALSE);      // Отключаем курсор
  mvprintw(0, 0, "Use arrows for control. Press 'F10' for EXIT");
  timeout(0); // Отключаем таймаут после нажатия клавиши в цикле
  int key_pressed = 0;
  int end_game = 0;
  bool out_of_bounds = FALSE;
  clock_t begin, current_time;
  double elapsed_millis;
  while (key_pressed != STOP_GAME) {
    key_pressed = getch(); // Считываем клавишу
    go(snake, &out_of_bounds);
    if (out_of_bounds) {
      printf("Game Over! Out of field!");
      break;
    }
    goTail(snake);
    if (checkIntersection(snake)) {
      break;
    }
    begin = clock();
    do {
      current_time = clock();
      elapsed_millis = (double)(current_time - begin) / CLOCKS_PER_SEC * 1000.0;
    } while (elapsed_millis < DELAY);

    changeDirection(snake, key_pressed);
#ifdef DEBUG
    printCoords(snake);
#endif
  }
  free(snake->tail);
  free(snake);
  endwin(); // Завершаем режим curses mod
  return 0;
}

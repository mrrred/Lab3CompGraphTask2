#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <GL/glut.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// Пути к изображениям для каждой грани (ЗАГЛУШКИ — замените на свои файлы)
#define FRONT_IMAGE_PATH  "front.bmp"
#define BACK_IMAGE_PATH   "back.bmp"
#define LEFT_IMAGE_PATH   "left.bmp"
#define RIGHT_IMAGE_PATH  "right.bmp"
#define TOP_IMAGE_PATH    "top.bmp"
#define BOTTOM_IMAGE_PATH "bottom.bmp"

// Глобальные переменные
GLuint texID[6];            // идентификаторы текстур по граням
int winWidth = 800, winHeight = 600; // размеры окна
float cameraYaw = 30.0f;
float cameraPitch = 30.0f;
float cameraDistance = 7.0f;
bool isLeftMouseDown = false;
int lastMouseX = 0, lastMouseY = 0;

// Переворот изображения по вертикали (чтобы нижняя строка была первой)
void flipImageVertically(unsigned char* data, int width, int height, int channels) {
    int rowSize = width * channels;
    unsigned char* row = new unsigned char[rowSize];
    for (int y = 0; y < height / 2; ++y) {
        unsigned char* top = data + y * rowSize;
        unsigned char* bottom = data + (height - 1 - y) * rowSize;
        memcpy(row, top, rowSize);
        memcpy(top, bottom, rowSize);
        memcpy(bottom, row, rowSize);
    }
    delete[] row;
}

GLuint loadTextureFromFile(const char* imagePath) {
    // 1. Загрузка изображения (принудительно 3 канала RGB)
    int channels;
    int imgWidth, imgHeight;
    unsigned char* imageData = stbi_load(imagePath, &imgWidth, &imgHeight, &channels, 3);
    if (!imageData) {
        fprintf(stderr, "Ошибка загрузки изображения: %s\n", imagePath);
        exit(1);
    }
    // Переворачиваем данные, чтобы OpenGL правильно интерпретировал начало текстуры
    flipImageVertically(imageData, imgWidth, imgHeight, 3);

    // 2. Создание имени текстуры
    GLuint textureId;
    glGenTextures(1, &textureId);
    // 3. Делаем текстуру активной
    glBindTexture(GL_TEXTURE_2D, textureId);

    // Выравнивание данных по байту
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    // 4. Создание текстуры в памяти (с генерацией mipmap)
    gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, imgWidth, imgHeight,
        GL_RGB, GL_UNSIGNED_BYTE, imageData);

    // 5. Установка параметров текстуры
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // 6. Режим взаимодействия текстуры с объектом (GL_MODULATE – учитывается цвет вершин)
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    // Освобождаем память изображения
    stbi_image_free(imageData);

    // Отвязываем текстуру (пока не нужна)
    glBindTexture(GL_TEXTURE_2D, 0);

    return textureId;
}

// Создание текстур из загруженных изображений
void initTextures() {
    texID[0] = loadTextureFromFile(FRONT_IMAGE_PATH);
    texID[1] = loadTextureFromFile(BACK_IMAGE_PATH);
    texID[2] = loadTextureFromFile(LEFT_IMAGE_PATH);
    texID[3] = loadTextureFromFile(RIGHT_IMAGE_PATH);
    texID[4] = loadTextureFromFile(TOP_IMAGE_PATH);
    texID[5] = loadTextureFromFile(BOTTOM_IMAGE_PATH);
}

// Рисование куба с наложенной текстурой на все грани
void drawCube() {
    // Передняя грань
    glBindTexture(GL_TEXTURE_2D, texID[0]);
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-1.0f, -1.0f, 1.0f);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(1.0f, -1.0f, 1.0f);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(1.0f, 1.0f, 1.0f);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-1.0f, 1.0f, 1.0f);
    glEnd();

    // Задняя грань
    glBindTexture(GL_TEXTURE_2D, texID[1]);
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-1.0f, -1.0f, -1.0f);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(-1.0f, 1.0f, -1.0f);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(1.0f, 1.0f, -1.0f);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(1.0f, -1.0f, -1.0f);
    glEnd();

    // Левая грань
    glBindTexture(GL_TEXTURE_2D, texID[2]);
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-1.0f, -1.0f, -1.0f);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(-1.0f, -1.0f, 1.0f);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(-1.0f, 1.0f, 1.0f);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-1.0f, 1.0f, -1.0f);
    glEnd();

    // Правая грань
    glBindTexture(GL_TEXTURE_2D, texID[3]);
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(1.0f, -1.0f, -1.0f);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(1.0f, 1.0f, -1.0f);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(1.0f, 1.0f, 1.0f);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(1.0f, -1.0f, 1.0f);
    glEnd();

    // Верхняя грань
    glBindTexture(GL_TEXTURE_2D, texID[4]);
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-1.0f, 1.0f, -1.0f);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(-1.0f, 1.0f, 1.0f);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(1.0f, 1.0f, 1.0f);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(1.0f, 1.0f, -1.0f);
    glEnd();

    // Нижняя грань
    glBindTexture(GL_TEXTURE_2D, texID[5]);
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-1.0f, -1.0f, -1.0f);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(1.0f, -1.0f, -1.0f);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(1.0f, -1.0f, 1.0f);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-1.0f, -1.0f, 1.0f);
    glEnd();
    glBindTexture(GL_TEXTURE_2D, 0);
}

// Функция отображения
void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // ========= 1. Рисуем 3D куб с текстурой =========
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    glColor3f(1.0f, 1.0f, 1.0f); // белый цвет для корректного отображения текстуры

    // Перспективная проекция
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, (double)winWidth / winHeight, 1.0, 100.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    const float degToRad = 3.14159265f / 180.0f;
    float yawRad = cameraYaw * degToRad;
    float pitchRad = cameraPitch * degToRad;
    float eyeX = cameraDistance * cosf(pitchRad) * sinf(yawRad);
    float eyeY = cameraDistance * sinf(pitchRad);
    float eyeZ = cameraDistance * cosf(pitchRad) * cosf(yawRad);

    gluLookAt(eyeX, eyeY, eyeZ, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0);

    drawCube();

    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);

    glutSwapBuffers();
}

// Изменение размера окна
void reshape(int w, int h) {
    winWidth = w;
    winHeight = h;
    glViewport(0, 0, w, h);
}

void mouseButton(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN) {
            isLeftMouseDown = true;
            lastMouseX = x;
            lastMouseY = y;
        }
        else {
            isLeftMouseDown = false;
        }
    }

    if (state == GLUT_DOWN && button == 3) {
        cameraDistance -= 0.3f;
        if (cameraDistance < 2.0f) cameraDistance = 2.0f;
        glutPostRedisplay();
    }
    else if (state == GLUT_DOWN && button == 4) {
        cameraDistance += 0.3f;
        if (cameraDistance > 20.0f) cameraDistance = 20.0f;
        glutPostRedisplay();
    }
}

void mouseMotion(int x, int y) {
    if (!isLeftMouseDown) return;

    int dx = x - lastMouseX;
    int dy = y - lastMouseY;

    cameraYaw += dx * 0.5f;
    cameraPitch -= dy * 0.5f;

    if (cameraPitch > 89.0f) cameraPitch = 89.0f;
    if (cameraPitch < -89.0f) cameraPitch = -89.0f;

    lastMouseX = x;
    lastMouseY = y;
    glutPostRedisplay();
}

// Инициализация OpenGL
void init() {
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    initTextures(); // загрузка изображений и создание текстур
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(winWidth, winHeight);
    glutCreateWindow("Лабораторная работа №5 — Изображение и текстура");

    init();

    glutReshapeFunc(reshape);
    glutDisplayFunc(display);
    glutMouseFunc(mouseButton);
    glutMotionFunc(mouseMotion);

    glutMainLoop();

    return 0;
}
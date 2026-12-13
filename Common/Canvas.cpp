#include "Canvas.h"
#include <cmath>

std::unique_ptr<Canvas> Canvas::_instance;

namespace
{
void DisplayFunc()
{
    Canvas::GetInstance().display();
}

void ReshapeFunc(int width, int height)
{
    if (width <= 0 || height <= 0) {
        return;
    }
    Canvas::GetInstance().reshape(static_cast<GLuint>(width), static_cast<GLuint>(height));
}

void MouseFunc(int button, int state, int x, int y)
{
    Canvas::GetInstance().onMouseButton(button, state, x, y);
}

void MotionFunc(int x, int y)
{
    Canvas::GetInstance().onMouseMotion(x, y);
}

void KeyboardFunc(unsigned char key, int x, int y)
{
    Canvas::GetInstance().onKeyboard(key, x, y);
}
} // namespace

Canvas::Canvas()
: _width(0)
, _height(0)
{
}

Canvas::~Canvas()
{
}

void Canvas::onMouseMotion(int x, int y)
{
    (void)x;
    (void)y;
}

void Canvas::clear()
{
    glClear(GL_COLOR_BUFFER_BIT);
}

void Canvas::swapBuffers()
{
    glutSwapBuffers();
}

void Canvas::drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue)
{
    drawPointF(static_cast<GLfloat>(cx), static_cast<GLfloat>(cy), red, green, blue);
}

void Canvas::drawPointF(GLfloat cx, GLfloat cy, GLubyte red, GLubyte green, GLubyte blue)
{
    const GLfloat glY = static_cast<GLfloat>(_height) - cy;
    glColor3ub(red, green, blue);
    glBegin(GL_POINTS);
    glVertex2f(cx + 0.5f, glY + 0.5f);
    glEnd();
}

void Canvas::drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue)
{
    drawCircleF(static_cast<GLfloat>(cx), static_cast<GLfloat>(cy), static_cast<GLfloat>(radius),
                red, green, blue, kDefaultLineWidth);
}

void Canvas::drawCircleF(GLfloat cx, GLfloat cy, GLfloat radius,
                         GLubyte red, GLubyte green, GLubyte blue, GLfloat lineWidth)
{
    drawEllipseF(cx, cy, radius, radius, 0.0f, red, green, blue, lineWidth);
}

void Canvas::drawEllipseF(GLfloat cx, GLfloat cy, GLfloat semiMajor, GLfloat semiMinor, GLfloat angleRad,
                          GLubyte red, GLubyte green, GLubyte blue, GLfloat lineWidth)
{
    if (semiMajor <= 0.0f || semiMinor <= 0.0f) {
        return;
    }

    static const int numSlices = 120;
    static const GLfloat twoPi = 2.0f * std::atan2f(0.0f, -1.0f);
    static const GLfloat deltaAngle = twoPi / static_cast<GLfloat>(numSlices);

    const GLfloat cosPhi = std::cosf(angleRad);
    const GLfloat sinPhi = std::sinf(angleRad);
    const GLfloat heightF = static_cast<GLfloat>(_height);

    glLineWidth(lineWidth);
    glColor3ub(red, green, blue);
    glBegin(GL_LINE_LOOP);
    GLfloat t = 0.0f;
    for (int i = 0; i < numSlices; ++i, t += deltaAngle) {
        const GLfloat lx = semiMajor * std::cosf(t);
        const GLfloat ly = semiMinor * std::sinf(t);
        const GLfloat canvasX = cx + lx * cosPhi - ly * sinPhi;
        const GLfloat canvasY = cy + lx * sinPhi + ly * cosPhi;
        glVertex2f(canvasX + 0.5f, (heightF - canvasY) + 0.5f);
    }
    glEnd();
    glLineWidth(kDefaultLineWidth);
}

void Canvas::drawText(GLint x, GLint y, const std::string& text,
                      GLubyte red, GLubyte green, GLubyte blue)
{
    const GLfloat glY = static_cast<GLfloat>(_height) - static_cast<GLfloat>(y);
    glColor3ub(red, green, blue);
    glRasterPos2f(static_cast<GLfloat>(x) + 0.5f, glY + 0.5f);
    for (unsigned char ch : text) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, ch);
    }
}

void Canvas::refresh()
{
    glutPostRedisplay();
}

void Canvas::reshape(GLuint width, GLuint height)
{
    _width = width;
    _height = height;
    glViewport(0, 0, _width, _height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, _width, 0, _height);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

Canvas& Canvas::GetInstance()
{
    return *_instance.get();
}

void Canvas::SetInstance(Canvas* instance)
{
    _instance.reset(instance);
}

void Canvas::create(GLuint width, GLuint height, const std::string& title)
{
    static const GLfloat pointSize = 10.0f;
    static const GLfloat backColor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    _width = width;
    _height = height;
    glutInitWindowSize(_width, _height);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE);
    glutCreateWindow(title.c_str());
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glClearColor(backColor[0], backColor[1], backColor[2], backColor[3]);
    glEnable(GL_POINT_SMOOTH);
    glPointSize(pointSize);
    glEnable(GL_LINE_SMOOTH);
    glLineWidth(kDefaultLineWidth);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glutDisplayFunc(DisplayFunc);
    glutReshapeFunc(ReshapeFunc);
    glutKeyboardFunc(KeyboardFunc);
    glutMouseFunc(MouseFunc);
    glutMotionFunc(MotionFunc);
    Canvas::SetInstance(this);
}

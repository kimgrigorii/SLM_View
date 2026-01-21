#include "SLM.h"

int main(int argc, char** argv) {
    setlocale(LC_ALL, "Russian");

    proj.layers = NULL;
    proj.lambda = 500.0;
    proj.angle = 45.0;
    proj.is_tm_mode = 0;

    setup_layers(10);

    printf("Программа запущена. Используйте мышь и клавиатуру.\n");
    printf("Для изменения длины волны используйте клавиши W|S\n");
    printf("Для изменения угла волны используйте клавиши A|D\n");
    printf("Для изменения количества слоев используйте клавиши +|-\n");
    printf("Для изменения поляризации используйте клавишу P\n");

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(900, 700);
    glutCreateWindow("Light Simulation Project");

    glEnable(GL_DEPTH_TEST);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMouseFunc(mouse_click);
    glutMotionFunc(mouse_move);
    glutKeyboardFunc(keyboard);

    glutMainLoop();

    if (proj.layers) free(proj.layers);
    return 0;
}
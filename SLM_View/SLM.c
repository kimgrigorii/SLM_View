#include "SLM.h"
ProjectData proj;

float camera_distance = 20.0f;
float camera_angle_x = 20.0f;
float camera_angle_y = -30.0f;
float camera_pan_x = 0.0f;
float camera_pan_y = 0.0f;

int mouse_last_x = 0, mouse_last_y = 0;
int mouse_mode = 0;
ComplexNumber complex_add(ComplexNumber a, ComplexNumber b) {
    ComplexNumber result = { a.real + b.real, a.imag + b.imag };
    return result;
}

ComplexNumber complex_sub(ComplexNumber a, ComplexNumber b) {
    ComplexNumber result = { a.real - b.real, a.imag - b.imag };
    return result;
}

ComplexNumber complex_mult(ComplexNumber a, ComplexNumber b) {
    ComplexNumber result;
    result.real = a.real * b.real - a.imag * b.imag;
    result.imag = a.real * b.imag + a.imag * b.real;
    return result;
}

ComplexNumber complex_div(ComplexNumber a, ComplexNumber b) {
    ComplexNumber result;
    double divider = b.real * b.real + b.imag * b.imag;
    result.real = (a.real * b.real + a.imag * b.imag) / divider;
    result.imag = (a.imag * b.real - a.real * b.imag) / divider;
    return result;
}

double complex_abs_squared(ComplexNumber a) {
    return a.real * a.real + a.imag * a.imag;
}

double to_radians(double degrees) {
    return degrees * PI / 180.0;
}

void setup_layers(int count) {
    if (count < 1) count = 1;
    if (proj.layers != NULL) free(proj.layers);

    proj.layer_count = count;
    proj.layers = (Layer*)malloc(sizeof(Layer) * proj.layer_count);

    for (int i = 0; i < proj.layer_count; i++) {
        proj.layers[i].d = 0.1;
        if (i % 2 == 0) proj.layers[i].n = 2.3;
        else proj.layers[i].n = 1.4;
    }
}

void calculate_physics() {
    ComplexNumber M[2][2] = { {{1,0}, {0,0}}, {{0,0}, {1,0}} };

    double lambda_microns = proj.lambda / 1000.0;
    double theta0 = to_radians(proj.angle);
    double n0 = 1.0;

    double cos0 = cos(theta0);
    double p0 = (proj.is_tm_mode == 0) ? (n0 * cos0) : (n0 / cos0);

    double n_sub = 1.0;
    double sin_sub = (n0 / n_sub) * sin(theta0);
    if (sin_sub >= 1.0) sin_sub = 0.999;

    double cos_sub = sqrt(1.0 - sin_sub * sin_sub);
    double p_sub = (proj.is_tm_mode == 0) ? (n_sub * cos_sub) : (n_sub / cos_sub);

    for (int i = 0; i < proj.layer_count; i++) {
        double n = proj.layers[i].n;
        double d = proj.layers[i].d;

        double sin_layer = (n0 / n) * sin(theta0);
        double cos_layer = sqrt(1.0 - sin_layer * sin_layer);
        double delta = (2.0 * PI / lambda_microns) * n * d * cos_layer;

        double p = (proj.is_tm_mode == 0) ? (n * cos_layer) : (n / cos_layer);

        ComplexNumber m11 = { cos(delta), 0 };
        ComplexNumber m22 = { cos(delta), 0 };
        ComplexNumber m12 = { 0, -sin(delta) / p };
        ComplexNumber m21 = { 0, -p * sin(delta) };

        ComplexNumber t00 = complex_add(complex_mult(M[0][0], m11), complex_mult(M[0][1], m21));
        ComplexNumber t01 = complex_add(complex_mult(M[0][0], m12), complex_mult(M[0][1], m22));
        ComplexNumber t10 = complex_add(complex_mult(M[1][0], m11), complex_mult(M[1][1], m21));
        ComplexNumber t11 = complex_add(complex_mult(M[1][0], m12), complex_mult(M[1][1], m22));

        M[0][0] = t00; M[0][1] = t01;
        M[1][0] = t10; M[1][1] = t11;
    }

    ComplexNumber p_sub_c = { p_sub, 0 };
    ComplexNumber p0_c = { p0, 0 };

    ComplexNumber termA = complex_add(M[0][0], complex_mult(M[0][1], p_sub_c));
    ComplexNumber termB = complex_add(M[1][0], complex_mult(M[1][1], p_sub_c));

    ComplexNumber num = complex_sub(complex_mult(termA, p0_c), termB);
    ComplexNumber den = complex_add(complex_mult(termA, p0_c), termB);

    ComplexNumber r_coeff = complex_div(num, den);
    proj.R = complex_abs_squared(r_coeff);
    proj.T = 1.0 - proj.R;
}

void draw_text_2d(float x, float y, char* text) {
    glRasterPos2f(x, y);
    for (char* c = text; *c != '\0'; c++) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    }
}

void render_hud() {
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, 800, 0, 600);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glColor3f(1.0, 1.0, 1.0);
    char buffer[100];

    sprintf(buffer, "Dlina volny: %.1f nm (W / S)", proj.lambda);
    draw_text_2d(10, 570, buffer);

    sprintf(buffer, "Ugol: %.1f deg (A / D)", proj.angle);
    draw_text_2d(10, 550, buffer);

    sprintf(buffer, "Sloi: %d (+ / -)", proj.layer_count);
    draw_text_2d(10, 530, buffer);

    sprintf(buffer, "Polarization: %s (P)", proj.is_tm_mode ? "TM" : "TE");
    draw_text_2d(10, 510, buffer);


    glColor3f(1.0, 0.6, 0.6);
    sprintf(buffer, "Otrazhenie (R): %.1f%%", proj.R * 100.0);
    draw_text_2d(10, 480, buffer);

    glColor3f(0.6, 1.0, 0.6);
    sprintf(buffer, "Propuskanie (T): %.1f%%", proj.T * 100.0);
    draw_text_2d(10, 460, buffer);

    int leg_x = 20;
    int leg_y = 100;

    glColor3f(1.0f, 1.0f, 0.0f);
    glRectf(leg_x, leg_y, leg_x + 15, leg_y + 15);
    glColor3f(0.9f, 0.9f, 0.9f);
    draw_text_2d(leg_x + 25, leg_y + 5, "- Padayushchaya volna (Input)");

    leg_y -= 25;
    glColor3f(1.0f, 0.0f, 0.0f);
    glRectf(leg_x, leg_y, leg_x + 15, leg_y + 15);
    glColor3f(0.9f, 0.9f, 0.9f);
    draw_text_2d(leg_x + 25, leg_y + 5, "- Otrazhennaya volna (Reflected)");

    leg_y -= 25;
    glColor3f(0.0f, 1.0f, 1.0f);
    glRectf(leg_x, leg_y, leg_x + 15, leg_y + 15);
    glColor3f(0.9f, 0.9f, 0.9f);
    draw_text_2d(leg_x + 25, leg_y + 5, "- Proshedshaya volna (Transmitted)");

    glColor3f(0.6f, 0.6f, 0.6f);
    draw_text_2d(10, 15, "LKM: Vraschenie | PKM: Dvigat | Koleso: Zoom");

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

void draw_wave_line(float x, float y, float z, float angle, float length, float scale, float r, float g, float b, float alpha) {
    if (alpha < 0.01) return;
    glColor4f(r, g, b, alpha);
    glBegin(GL_LINE_STRIP);

    float dir_y = -cos(angle);
    float dir_z = sin(angle);
    float perp_y = -dir_z;
    float perp_z = dir_y;

    int segments = (int)(length * 40);
    if (segments < 2) segments = 2;

    for (int i = 0; i <= segments; i++) {
        float t = (float)i / segments * length;
        float val = 0.2f * sin(t * 20.0f / scale);
        glVertex3f(x, y + dir_y * t + perp_y * val, z + dir_z * t + perp_z * val);
    }
    glEnd();
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();
    calculate_physics();

    double look_target_y = -proj.layer_count * 0.05;
    gluLookAt(camera_pan_x, camera_pan_y, camera_distance,
        camera_pan_x, camera_pan_y + look_target_y, 0,
        0, 1, 0);

    glRotatef(camera_angle_x, 1, 0, 0);
    glRotatef(camera_angle_y, 0, 1, 0);

    double current_y = 0.0;
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    for (int i = 0; i < proj.layer_count; i++) {
        double thick = proj.layers[i].d;
        if (proj.layers[i].n > 1.5) glColor4f(0.2f, 0.5f, 0.8f, 0.3f);
        else glColor4f(0.2f, 0.8f, 0.5f, 0.3f);

        glPushMatrix();
        glTranslatef(0.0f, (float)(current_y - thick / 2.0), 0.0f);
        glScalef(4.0f, (float)thick, 4.0f);
        glutSolidCube(1.0);
        glPopMatrix();

        glColor3f(0.6f, 0.6f, 0.6f);
        glPushMatrix();
        glTranslatef(0.0f, (float)(current_y - thick / 2.0), 0.0f);
        glScalef(4.01f, (float)thick, 4.01f);
        glutWireCube(1.0);
        glPopMatrix();
        current_y -= thick;
    }

    glLineWidth(2.0);
    double rad = to_radians(proj.angle);

    draw_wave_line(0, 2.0, -2.0 * tan(rad), rad, 2.5, 1.0, 1.0f, 1.0f, 0.0f, 1.0f);

    draw_wave_line(0, 0, 0, PI - rad, 2.5, 1.0, 1.0f, 0.0f, 0.0f, (float)proj.R);

    double ray_y = 0, ray_z = 0;
    double current_n = 1.0;
    double current_ang = rad;

    for (int i = 0; i < proj.layer_count; i++) {
        double next_n = proj.layers[i].n;
        double sin_next = (current_n / next_n) * sin(current_ang);
        double next_ang = asin(sin_next);
        double len = proj.layers[i].d / cos(next_ang);

        draw_wave_line(0, (float)ray_y, (float)ray_z, (float)next_ang, (float)len, 1.0 / next_n, 0.0f, 1.0f, 0.0f, 0.5f);

        ray_y -= proj.layers[i].d;
        ray_z += proj.layers[i].d * tan(next_ang);
        current_n = next_n;
        current_ang = next_ang;
    }

    draw_wave_line(0, (float)ray_y, (float)ray_z, (float)current_ang, 2.0, 1.0, 0.0f, 1.0f, 1.0f, (float)proj.T);

    glDisable(GL_BLEND);
    render_hud();
    glutSwapBuffers();
}

void reshape(int w, int h) {
    if (h == 0) h = 1;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, (float)w / h, 0.1, 100.0);
    glMatrixMode(GL_MODELVIEW);
}

void keyboard(unsigned char key, int x, int y) {
    switch (key) {
    case 'w': case 'W': proj.lambda += 10.0; break;
    case 's': case 'S': proj.lambda -= 10.0; if (proj.lambda < 100) proj.lambda = 100; break;
    case 'd': case 'D': proj.angle += 1.0; if (proj.angle > 85) proj.angle = 85; break;
    case 'a': case 'A': proj.angle -= 1.0; if (proj.angle < 0) proj.angle = 0; break;
    case 'p': case 'P': proj.is_tm_mode = !proj.is_tm_mode; break;
    case '+': case '=': setup_layers(proj.layer_count + 1); break;
    case '-': case '_': setup_layers(proj.layer_count - 1); break;
    case 27: exit(0);
    }
    glutPostRedisplay();
}

void mouse_click(int button, int state, int x, int y) {
    if (state == GLUT_DOWN) {
        mouse_last_x = x; mouse_last_y = y;
        if (button == GLUT_LEFT_BUTTON) mouse_mode = 1;
        else if (button == GLUT_RIGHT_BUTTON) mouse_mode = 2;
    }
    else mouse_mode = 0;

    if (button == 3) camera_distance -= 1.0f;
    if (button == 4) camera_distance += 1.0f;
    glutPostRedisplay();
}

void mouse_move(int x, int y) {
    if (mouse_mode == 1) {
        camera_angle_y += (x - mouse_last_x) * 0.5f;
        camera_angle_x += (y - mouse_last_y) * 0.5f;
    }
    else if (mouse_mode == 2) {
        camera_pan_x -= (x - mouse_last_x) * 0.05f;
        camera_pan_y += (y - mouse_last_y) * 0.05f;
    }
    mouse_last_x = x; mouse_last_y = y;
    glutPostRedisplay();
}
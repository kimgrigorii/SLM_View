#ifndef SLM_H
#define SLM_H

#define _CRT_SECURE_NO_WARNINGS
#define PI 3.1415926535

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <locale.h>
#include <GL/freeglut.h>

typedef struct {
    double real;
    double imag;
} ComplexNumber;

typedef struct {
    double d; 
    double n; 
} Layer;

typedef struct {
    double lambda;      
    double angle;      
    int is_tm_mode;    

    int layer_count;
    Layer* layers;

    double R; 
    double T; 
} ProjectData;

extern ProjectData proj;

extern float camera_distance;
extern float camera_angle_x;
extern float camera_angle_y;
extern float camera_pan_x;
extern float camera_pan_y;

extern int mouse_last_x;
extern int mouse_last_y;
extern int mouse_mode;

ComplexNumber complex_add(ComplexNumber a, ComplexNumber b);
ComplexNumber complex_sub(ComplexNumber a, ComplexNumber b);
ComplexNumber complex_mult(ComplexNumber a, ComplexNumber b);
ComplexNumber complex_div(ComplexNumber a, ComplexNumber b);
double complex_abs_squared(ComplexNumber a);
double to_radians(double degrees);

void setup_layers(int count);
void calculate_physics();

void draw_text_2d(float x, float y, char* text);
void render_hud();
void draw_wave_line(float x, float y, float z, float angle, float length, float scale, float r, float g, float b, float alpha);
void display();
void reshape(int w, int h);
void keyboard(unsigned char key, int x, int y);
void mouse_click(int button, int state, int x, int y);
void mouse_move(int x, int y);

#endif 

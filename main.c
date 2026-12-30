#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <unistd.h>

struct Color{
  int r;
  int g;
  int b;
};

struct Point{
  double x;
  double y;
  struct Color c;
};

//Function declaration
struct Color lerpColor(struct Color c1, struct Color c2, struct Color c3,
		       double lambda1, double lambda2, double lambda3);
void rotateShape(int size, struct Point* points, double theta, double cx, double cy);
float smoothstep (float edge0, float edge1, float x);
float clamp(float x, float lowerlimit, float upperlimit);



int main(){
  //Buffer for the stdout stream
  static char buf[1 << 16];

  //Canva
  int scale = 6;
  int width = 12 * scale;
  int heigth = 6 * scale;

  //Color
  struct Color c1 = {0, 255, 255};
  struct Color c2 = {255, 255, 0};
  struct Color c3 = {255, 0, 255};

  //Triangle
  double cx = width / 2.0;
  double cy = heigth / 2.0;
  double r = width / 2.0 - 0.5;
  struct Point points[] = {
    {cx                  , cy - r / 2, c1},
    {cx - r * cos(M_PI/6), cy + r / 4, c2},
    {cx + r * cos(M_PI/6), cy + r / 4, c3},
  };
  //Frame
  int frameRate = 60;
  
  //Rotation step
  double rotationPerSec = 1.5;
  double theta = (M_PI / rotationPerSec) / frameRate;
  
  //This function allow to store output stream inside a buffer before displaying it in the terminal
  //It does accelerate the proccess compare to printing each character
  setvbuf(stdout, buf, _IOFBF, sizeof buf);

  //Draw
  printf("\033[2J"); 
  while(true){
    printf("\033[H");
    for(int y = 0; y < heigth; y++){
      for(int x = 0; x < width; x++){
	struct Point p1 = points[0]; 
	struct Point p2 = points[1];
	struct Point p3 = points[2];
	double xc = x + 0.5;
	double yc = y + 0.5;
	//Barycentric coordinates
	double lambda1 = ((p2.y - p3.y) * (xc - p3.x) + (p3.x - p2.x) * (yc - p3.y)) /
	  ((p2.y - p3.y) * (p1.x - p3.x) + (p3.x - p2.x) * (p1.y - p3.y));
	double lambda2 = ((p3.y - p1.y) * (xc - p3.x) + (p1.x - p3.x) * (yc - p3.y)) /
	  ((p2.y - p3.y) * (p1.x - p3.x) + (p3.x - p2.x) * (p1.y - p3.y));
	double lambda3 = 1 - lambda1 - lambda2;
	//Value out of the triangle
	if (lambda1 < -1e-9 || lambda2 < -1e-9 || lambda3 < -1e-9)
	  {
	    printf("\033[0m ");
	    continue;
	  }
	//Smoothing the barycentric coordinate
	lambda1 = smoothstep(0.0, 1.0, lambda1);
	lambda2 = smoothstep(0.0, 1.0, lambda2);
	lambda3 = smoothstep(0.0, 1.0, lambda3);
	//Interpolation
	struct Color c = lerpColor(p1.c, p2.c, p3.c, lambda1, lambda2, lambda3);
	printf("\033[38;2;%d;%d;%d;48;2;%d;%d;%dm▌\033[0m", c.r, c.g, c.b, c.r, c.g, c.b);
	//printf("\033[48;2;%d;%d;%dm \033[0m", c.r, c.g, c.b);
      }
      printf("\n");
    }
    //Flush the stream to print when the full canva is draw
    fflush(stdout);
    usleep(1e6 / frameRate); //usleep in microseconds
    rotateShape(3,points,theta,cx,cy);
  }
  return 0;
}

struct Color lerpColor(struct Color c1, struct Color c2, struct Color c3,
		       double lambda1, double lambda2, double lambda3){
  ///Interpolate the Color of the current pixel
  return (struct Color)
    {
      .r = c1.r * lambda1 + c2.r * lambda2 + c3.r * lambda3,
      .g = c1.g * lambda1 + c2.g * lambda2 + c3.g * lambda3,
      .b = c1.b * lambda1 + c2.b * lambda2 + c3.b * lambda3,
    };
}

float smoothstep (float edge0, float edge1, float x) {
  // Scale, and clamp x to 0..1 range
  x = clamp((x - edge0) / (edge1 - edge0), 0.0, 1.0);
  return 6.0f * pow(x,5) - 15 * pow(x,4) + 10 * pow(x,3);
}

float clamp(float x, float lowerlimit, float upperlimit) {
  if (x < lowerlimit) return lowerlimit;
  if (x > upperlimit) return upperlimit;
  return x;
}

void rotateShape(int size, struct Point* points, double theta, double cx, double cy)
{
  for(int i = 0; i < size; i++){
    double x = points[i].x - cx;
    double y = (points[i].y - cy) * 2;
    points[i].x = cx + x * cos(theta) - y * sin(theta);
    points[i].y = cy + (x * sin(theta) + y * cos(theta)) / 2;
  }
}

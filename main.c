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

struct Vector2D{
  double x;
  double y;
};

//Function declaration
struct Color lerpColor(struct Color c1, struct Color c2, struct Color c3,
		       double lambda1, double lambda2, double lambda3);
void rotateShape(int size, struct Point* points, double theta, double cx, double cy);
float smoothstep (float edge0, float edge1, float x);
float clamp(float x, float lowerlimit, float upperlimit);
double cotangent (struct Point a, struct Point b, struct Point c);
double scalarProduct(struct Vector2D a, struct Vector2D b);
double crossProduct(struct Vector2D a, struct Vector2D b);
void computeBarycentric(int size, struct Point* vertex, struct Point pixel, double* lambdas);

int main(){
  //Buffer for the stdout stream
  static char buf[1 << 16];

  //Canva
  int scale = 10;
  int width = 12 * scale;
  int heigth = 6 * scale;

  //Color
  struct Color c1 = {200, 200, 0};
  struct Color c2 = {0, 200, 200};  
  struct Color c3 = {200, 0, 200};     

  //Triangle
  double cx = width / 2.0;
  double cy = heigth / 2.0;
  double r = width / 2.0 - 0.5;
  struct Point points[] = {
    {cx + r * cos(M_PI/2), cy - r / 2 * sin(M_PI/2), c1},
    {cx - r * cos(M_PI/6), cy + r / 2 * sin(M_PI/6), c2},
    {cx + r * cos(M_PI/6), cy + r / 2 * sin(M_PI/6), c3},
  };
  //TODO automatiser le nombre de point genre inclure une variable size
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
	struct Point topSquare = {x + 0.5, y + 0.25, {0,0,0}};
	struct Point botSquare = {x + 0.5, y + 0.75, {0,0,0}};	
	//Barycentric coordinates
	double lambdas1[3];
	computeBarycentric(3, points, topSquare, lambdas1);
	double lambdas2[3];
	computeBarycentric(3, points, botSquare, lambdas2);
	//Value out of the triangle
	bool topOut  = lambdas1[0] < -1e-9 || lambdas1[1] < -1e-9 || lambdas1[2] < -1e-9;
	bool botOut = lambdas2[0] < -1e-9 || lambdas2[1] < -1e-9 || lambdas2[2] < -1e-9;
	if (topOut && botOut)
	  {
	    printf(" ");
	    continue;
	  }
	//Smoothing the barycentric coordinate
	for(int i = 0; i < 3; i++)
	  {
	    lambdas1[i] = smoothstep(0.0, 1.0, lambdas1[i]);
	    lambdas2[i] = smoothstep(0.0, 1.0, lambdas2[i]);
	  }
	//Interpolation
	struct Color cTop   = lerpColor(points[0].c, points[1].c, points[2].c, lambdas1[0] , lambdas1[1], lambdas1[2]);
	struct Color cBot  = lerpColor(points[0].c, points[1].c, points[2].c, lambdas2[0] , lambdas2[1], lambdas2[2]);
	//Only one character per cell: keep the default background on the half outside
	if (topOut)
	  printf("\033[38;2;%d;%d;%dm▄\033[0m", cBot.r, cBot.g, cBot.b);
	else if (botOut)
	  printf("\033[38;2;%d;%d;%dm▀\033[0m", cTop.r, cTop.g, cTop.b);
	else
	  printf("\033[38;2;%d;%d;%d;48;2;%d;%d;%dm▀\033[0m", cTop.r, cTop.g, cTop.b, cBot.r, cBot.g, cBot.b);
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
		       double lambda1, double lambda2, double lambda3)
{
  ///Interpolate the Color of the current pixel
  return (struct Color)
    {
      .r = int(round(sqrt(c1.r * c1.r * lambda1 + c2.r * c2.r * lambda2 + c3.r * c3.r * lambda3))),
      .g = int(round(sqrt(c1.g * c1.g * lambda1 + c2.g * c2.g * lambda2 + c3.g * c3.g * lambda3))),
      .b = int(round(sqrt(c1.b * c1.b * lambda1 + c2.b * c2.b * lambda2 + c3.b * c3.b * lambda3))),
    };
}

float smoothstep (float edge0, float edge1, float x)
{
  // Scale, and clamp x to 0..1 range
  x = clamp((x - edge0) / (edge1 - edge0), 0.0, 1.0);
  return 6.0f * pow(x,5) - 15 * pow(x,4) + 10 * pow(x,3);
}

float clamp(float x, float lowerlimit, float upperlimit)
{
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

//Cotangent of the signed angle from (c - b) to (a - b): the sign is needed for pixels outside the shape
double cotangent (struct Point a, struct Point b, struct Point c)
{
  struct Vector2D ba = {a.x - b.x, a.y - b.y};
  struct Vector2D bc = {c.x - b.x, c.y - b.y};
  return scalarProduct(bc,ba) / crossProduct(bc, ba);
}

double scalarProduct(struct Vector2D a, struct Vector2D b)
{
  return a.x * b.x + a.y * b.y;
}

double crossProduct(struct Vector2D a, struct Vector2D b)
{
  return a.x * b.y - b.x * a.y;
}

 double normL2(struct Vector2D a)
 {
   return sqrt(a.x * a.x + a.y * a.y);
 }
 
 void computeBarycentric(int size, struct Point* vertex, struct Point pixel, double* lambdas)
 {
   double weigthSum = 0;
   for(int i = 0; i < size; i++)
     {
       struct Point prev = vertex[(i + size - 1) % size];
       struct Point next = vertex[(i + 1) % size];
       struct Vector2D pixelVertex = {pixel.x - vertex[i].x,pixel.y - vertex[i].y};
       //Both angles are oriented the same way (next -> pixel -> prev)
       lambdas[i] = (cotangent(prev,vertex[i],pixel) + cotangent(pixel,vertex[i],next)) /
	            pow(normL2(pixelVertex),2);
       weigthSum += lambdas[i];
     }
   for(int i = 0; i < size;i++)
     {
       lambdas[i] /= weigthSum;
     }
 }

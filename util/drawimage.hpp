// picks correct image for car/ball based on angle of rotation
#ifndef DRAWIMAGE
#define DRAWIMAGE

#include "../simulator_libraries/FEHImages.h"
#include <cmath>

#define PI 3.141592653589

void drawimagecar1(float x1, float y1, float x2, float y2, std::vector<FEHImage> p){
    float theta = std::atan2(y1 - y2, x2 - x1);
    if (theta < 0){
        theta += 2.0 * PI;
    }

    theta = theta * (180.0 / PI);

    if (theta <= 11.25 || theta > 348.75){
        p[0].Draw(x1, y1);
    }
    else if(theta <= 33.75 && theta > 11.25){
        p[1].Draw(x1, y1-7);
    }
    else if(theta <= 56.25 && theta > 33.75){
        p[2].Draw(x1, y1-14);
    }
    else if(theta <= 78.75 && theta > 56.25){
        p[3].Draw(x1, y1-21);
    }
    else if(theta <= 101.25 && theta > 78.75){
        p[4].Draw(x1, y1-27);
    }
    else if(theta <= 123.75 && theta > 101.25){
        p[5].Draw(x1-9, y1-26);
    }
    else if(theta <= 146.25 && theta > 123.75){
        p[6].Draw(x1-15, y1-23);
    }
    else if(theta <= 168.75 && theta > 146.25){
        p[7].Draw(x1-22, y1-18);
    }
    else if(theta <= 191.25 && theta > 168.75){
        p[8].Draw(x1-27, y1-12);
    }
    else if(theta <= 213.75 && theta > 191.25){
        p[9].Draw(x1-27, y1-9);
    }
    else if(theta <= 236.25 && theta > 213.75){
        p[10].Draw(x1-24, y1-5);
    }
    else if(theta <= 258.75 && theta > 236.25){
        p[11].Draw(x1-19, y1);
    }
    else if(theta <= 281.25 && theta > 258.75){
        p[12].Draw(x1-12, y1);
    }
    else if(theta <= 303.75 && theta > 281.25){
        p[13].Draw(x1-7, y1);
    }
    else if(theta <= 326.25 && theta > 303.75){
        p[14].Draw(x1-4, y1);
    }
    else if(theta <= 348.75 && theta > 326.25){
        p[15].Draw(x1-2, y1);
    }

}
void drawimagecar2(float x1, float y1, float x2, float y2, std::vector<FEHImage> p){
    float theta = std::atan2(y2 - y1, x2 - x1);
    if (theta < 0){
        theta += 2.0 * PI;
    }

    theta = theta * (180.0 / PI);

    if (theta <= 11.25 || theta > 348.75){
        p[0].Draw(x1, y1);
    }
    else if(theta <= 33.75 && theta > 11.25){
        p[1].Draw(x2-27, y2-9);
    }
    else if(theta <= 56.25 && theta > 33.75){
        p[2].Draw(x2-24, y2-15);
    }
    else if(theta <= 78.75 && theta > 56.25){
        p[3].Draw(x2-19, y2-21);
    }
    else if(theta <= 101.25 && theta > 78.75){
        p[4].Draw(x2-12, y2-27);
    }
    else if(theta <= 123.75 && theta > 101.25){
        p[5].Draw(x2-8, y2-26);
    }
    else if(theta <= 146.25 && theta > 123.75){
        p[6].Draw(x2-4, y2-23);
    }
    else if(theta <= 168.75 && theta > 146.25){
        p[7].Draw(x2-2, y2-18);
    }
    else if(theta <= 191.25 && theta > 168.75){
        p[8].Draw(x2, y2-12);
    }
    else if(theta <= 213.75 && theta > 191.25){
        p[9].Draw(x2, y2-8);
    }
    else if(theta <= 236.25 && theta > 213.75){
        p[10].Draw(x2, y2-4);
    }
    else if(theta <= 258.75 && theta > 236.25){
        p[11].Draw(x2, y2);
    }
    else if(theta <= 281.25 && theta > 258.75){
        p[12].Draw(x2, y2);
    }
    else if(theta <= 303.75 && theta > 281.25){
        p[13].Draw(x2-10, y2);
    }
    else if(theta <= 326.25 && theta > 303.75){
        p[14].Draw(x2-16, y2);
    }
    else if(theta <= 348.75 && theta > 326.25){
        p[15].Draw(x2-20, y2);
    }
}

/*void drawimageball(float x1, float x2, float y1, float y2, std::vector<FEHImage> b){
    float theta = std::atan2(y1 - y2, x2 - x1);
    if (theta < 0){
        theta += 2.0 * PI;
    }

    theta = theta * (180.0 / PI);

    if ((theta <= 11.25 || theta > 348.75) || (theta <= 191.25 && theta > 168.75)){
        b[0].Draw();
    }
    else if((theta <= 33.75 && theta > 11.25) || (theta <= 213.75 && theta > 191.25)){
        b[1].Draw();
    }
    else if((theta <= 56.25 && theta > 33.75) || (theta <= 236.25 && theta > 213.75)){
        b[2].Draw();
    }
    else if((theta <= 78.75 && theta > 56.25) || (theta <= 258.75 && theta > 236.25)){
        b[3].Draw();
    }
    else if((theta <= 101.25 && theta > 78.75) || (theta <= 281.25 && theta > 258.75)){
        b[4].Draw();
    }
    else if((theta <= 123.75 && theta > 101.25) || (theta <= 303.75 && theta > 281.25)){
        b[5].Draw();
    }
    else if((theta <= 146.25 && theta > 123.75) || (theta <= 326.25 && theta > 303.75)){
        b[6].Draw();
    }
    else if((theta <= 168.75 && theta > 146.25) || (theta <= 348.75 && theta > 326.25)){
        b[7].Draw();
    }
}*/

#endif

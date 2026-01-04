//IMPORTS
#include "raylib/raylib.h"
#include <vector>
#include <iostream>
#include <random>
#include <cmath>
#include <fstream>
using namespace std;

//GLOBALS
int screenWidth;
int screenHeight;
float bgscale;
bool hitbox = 0;
bool fps = 0;

//Constants
const int gravity = 1;
const int jumpheight = 18;
const int pipespeed = 5;
const float scale = 3.0f;
const int beforepipes = 9;
const int framesperflap = 4;
const int fallspeedhitboxchange = 10;
const int bgscrollspeed = 2;
const int scorechardist = 5;

//Random
int randomint(int min, int max){
    static mt19937 gen(random_device{}());
    uniform_int_distribution<> dist(min, max);
    return dist(gen);
}

//TEXTURE-(UN)LOADING
struct Textures {

    Texture2D bird;
    vector<Texture2D> birds;
    Texture2D pipe;
    Texture2D base;
    Texture2D bg;
    vector<Texture2D> numbers;
    Texture2D msg;

    Textures() {
        bird = LoadTexture("assets/yellowbird-upflap.png");
        birds.push_back(LoadTexture("assets/yellowbird-upflap.png"));
        birds.push_back(LoadTexture("assets/yellowbird-midflap.png"));
        birds.push_back(LoadTexture("assets/yellowbird-downflap.png"));
        
        pipe = LoadTexture("assets/pipe-green.png");

        base = LoadTexture("assets/base.png");

        bg = LoadTexture("assets/background-day.png");

        for (int i = 0; i < 10; i++){
            string filename = "assets/"+to_string(i)+".png";
            numbers.push_back(LoadTexture(filename.c_str()));
        }
        
        msg = LoadTexture("assets/message.png");
    }

    ~Textures() {
        UnloadTexture(bird);
        for (Texture2D t : birds){
            UnloadTexture(t);
        }
        UnloadTexture(pipe);
        UnloadTexture(base);
        UnloadTexture(bg);
        for (Texture2D t: numbers){
            UnloadTexture(t);
        }
        UnloadTexture(msg);
    }

};



//NEWGAME
vector<int> newgame(int basescroll, int bgscroll){
    vector<int> game = {};
    //Bird
    game.push_back(screenWidth/3);      //Bird_x
    game.push_back(screenHeight/2);     //Bird_y
    game.push_back(0);                  //Bird_y_speed
    game.push_back(0);                  //Score
    game.push_back(0);                  //Death
    game.push_back(0);                  //Pixels until Pipe-spawn (Spawns immediately)
    game.push_back(0);                  //Flapticks
    game.push_back(basescroll);         //Base-Scroll
    game.push_back(bgscroll);           //Bg-Scroll

    return game;
}

//Update-Func
int updatebase(Textures& textures, int pos){
    return (pos + pipespeed) % (int)floor(textures.base.width * scale);
}

int updatebg(Textures& textures, int pos){
    return (pos + bgscrollspeed) % (int)floor(textures.bg.width*bgscale);
}

//game = {birdx, birdy, birdyspeed, score, death, next_pipe_x, flapticks, base_scrole, bg_scroll, pipes}
//pipe = {x, y, gapheight, point}
//UPDATEGAME
vector<int> update(vector<int> game, bool input, Textures& textures){
    
    //Bird
    if (input){
        game[2] = - jumpheight;         //Jump
    }
    game[1] += game[2];                 //Apply Speed_y to Y-Pos
    game[2] += gravity;                 //Apply Gravity to Speed_y
    game[6] = (game[6]+1)%(4*framesperflap);

    //Pipes
    int i = beforepipes;
    while (static_cast<int>(game.size()) > i){
        game[i] -= pipespeed;           //Move Pipe
        if (game[i] <= game[0]){
            if (!game[i+3]){
                game[3]++;              //Score
                game[i+3] = 1;
            }
        }
        if (game[i] <= -textures.pipe.width*scale){
            game.erase(game.begin()+i,game.begin()+i+4);    //Delete Pipe
        } else {
            i += 4;
        }
    }
    game[5] -= pipespeed;
    if (game[5] <= 0){                                      //New_Pipe
        game.push_back(screenWidth);
        game.push_back(randomint(100,screenHeight-500));
        game.push_back(randomint(300,400));
        game.push_back(0);
        game[5] = randomint(600,800);
    }
    
    //Death
    //Get Bird Hitbox
    Rectangle bird_hitbox;
    if (game[2]>fallspeedhitboxchange){
        bird_hitbox = {(float)game[0],game[1]+textures.bird.height*0.4f,textures.bird.height*scale*0.6f,textures.bird.width*scale*0.8f};
    } else {
        bird_hitbox = {game[0]+textures.bird.width*scale/10,game[1]+textures.bird.height*0.6f,textures.bird.width*scale*0.8f,textures.bird.height*scale*0.6f};
    }
    //Check Pipe Collision
    i = beforepipes;
    while (static_cast<int>(game.size()) > i){
        Rectangle lower_pipe_hitbox = {game[i],game[i+1]+game[i+2],textures.pipe.width*scale,textures.pipe.height*scale};
        Rectangle upper_pipe_hitbox = {game[i],game[i+1]-textures.pipe.height*scale,textures.pipe.width*scale,textures.pipe.height*scale};
        if (CheckCollisionRecs(bird_hitbox,lower_pipe_hitbox) || CheckCollisionRecs(bird_hitbox,upper_pipe_hitbox)){
            game[4] = 1;
            break;
        }
        i += 4;
    }
    //Check Top&Bottom Collision
    Rectangle base_hitbox = {0.0f,(float)(screenHeight-textures.base.height*scale/2.0f),(float)(screenWidth),(float)(textures.base.height*scale/2.0f)};
    Rectangle top_hitbox = {0.0f,-10.0f,(float)(screenWidth),10.0f};
    if (CheckCollisionRecs(bird_hitbox,base_hitbox) || CheckCollisionRecs(bird_hitbox,top_hitbox)){
        game[4] = 1;
    }


    //Scroll Base
    game[7] = updatebase(textures,game[7]);
    //Scroll Bg
    game[8] = updatebg(textures, game[8]);
    return game;
}


void checkdebugtoggle(){
    if (IsKeyPressed(KEY_F)){
        fps = !fps;
    }
    if (IsKeyPressed(KEY_H)){
        hitbox = !hitbox;
    }
}


// DRAW-FUNC
Rectangle get_source(Texture2D& texture){
    Rectangle r = {0,0,(float)texture.width,(float)texture.height};
    return r;
}

Rectangle get_dest(Texture2D& texture, float posx, float posy, float size){
    Rectangle r = {posx,posy,texture.width*size,texture.height*size};
    return r;
}

Rectangle vert_flip(Rectangle r){
    r.height *= -1;
    return r;
}

void drawbase(Textures& textures, int basepos){
    float pos = -(float)basepos;
    while (pos < screenWidth){
        DrawTexturePro(textures.base,get_source(textures.base),get_dest(textures.base,pos,(float)(screenHeight-textures.base.height*scale/2),scale),{0,0},0.0f,WHITE);
        pos += (textures.base.width*scale);
    }
}

void drawbg(Textures& textures, int basepos){
    float pos = -(float)basepos;
    while (pos < screenWidth){
        DrawTexturePro(textures.bg,get_source(textures.bg),get_dest(textures.bg,pos,0,bgscale),{0,0},0.0f,WHITE);
        pos += textures.bg.width*bgscale;
    }
}

void drawscore(Textures& textures, int score, int highscore){
    string s = to_string(score);
    string h = to_string(highscore);
    float hscale = 3.0f;
    float width = -(float)scorechardist;
    for (int i = 0; i < static_cast<int>(s.size()); i++){
        width += scorechardist + textures.numbers[s[i]-'0'].width*scale;
    }
    float pos = screenWidth/2.0f - width/2.0f;
    for (int i = 0; i < static_cast<int>(s.size()); i++){
        int n = s[i] - '0';
        DrawTexturePro(textures.numbers[n],get_source(textures.numbers[n]),get_dest(textures.numbers[n],pos,50.0f,scale),{0,0},0.0f,WHITE);
        pos += scorechardist + textures.numbers[n].width*scale;
    }
    width = -(float)scorechardist;
    for (int i = 0; i < static_cast<int>(h.size()); i++){
        width += scorechardist + textures.numbers[h[i]-'0'].width*scale;
    }
    pos = screenWidth/2.0f - width/2.0f/hscale;
    for (int i = 0; i < static_cast<int>(h.size()); i++){
        int n = h[i] - '0';
        DrawTexturePro(textures.numbers[n],get_source(textures.numbers[n]),get_dest(textures.numbers[n],pos,180.0f,scale/hscale),{0,0},0.0f,WHITE);
        pos += (scorechardist + textures.numbers[n].width*scale)/hscale;
    }
}

void drawfps(){
    string fps = "FPS: " + to_string((int)round(1.0/GetFrameTime()));
    DrawText(fps.c_str(),20,screenHeight/12*11,20,WHITE);
}
//DRAW
void drawgame(Textures& textures, vector<int> game, int highscore){
    BeginDrawing();
    ClearBackground(RAYWHITE);

    //Bg
    drawbg(textures,game[8]);

    //Bird
    //Flap Animation
    int bird_flap_id = (game[6]/framesperflap)%4;
    if (bird_flap_id == 3){
        bird_flap_id = 1;
    }
    //Bird Angle
    float angle = (game[2]<0) ? (-30.0f):(-30.0f+game[2]*5.0f);
    if (angle>90){
        angle = 90.0;
    }
    //Draw Bird
    DrawTexturePro(textures.birds[bird_flap_id],
        get_source(textures.birds[bird_flap_id]),
        get_dest(textures.birds[bird_flap_id],
            (float)game[0]+(float)textures.birds[bird_flap_id].width,
            (float)game[1]+(float)textures.birds[bird_flap_id].height,
            scale),
        {(float)textures.birds[bird_flap_id].width,(float)textures.birds[bird_flap_id].height},
        angle,
        WHITE);

    //Pipes
    int i = beforepipes;
    while (static_cast<int>(game.size()) > i){
        DrawTexturePro(textures.pipe,get_source(textures.pipe),get_dest(textures.pipe,(float)game[i],(float)(game[i+1]+game[i+2]),scale),{0,0},0.0f,WHITE);
        DrawTexturePro(textures.pipe,vert_flip(get_source(textures.pipe)),get_dest(textures.pipe,(float)game[i],(float)(game[i+1]-textures.pipe.height*scale),scale),{0,0},0.0f,WHITE);
        i += 4;
    }

    //Base
    drawbase(textures,game[7]);

    //Score
    drawscore(textures,game[3],highscore);

    //FPS
    if (fps) drawfps();

    //Hitbox
    if (hitbox){
        //Bird
        Rectangle bird_hitbox;
        if (game[2]>fallspeedhitboxchange){
            bird_hitbox = {(float)game[0],game[1]+textures.bird.height*0.4f,textures.bird.height*scale*0.6f,textures.bird.width*scale*0.8f};
        } else {
            bird_hitbox = {game[0]+textures.bird.width*scale/10,game[1]+textures.bird.height*0.6f,textures.bird.width*scale*0.8f,textures.bird.height*scale*0.6f};
        }
        DrawRectangleLinesEx(bird_hitbox, 2, RED);

        //Pipes
        i = beforepipes;
        while (static_cast<int>(game.size()) > i){
            Rectangle lower_pipe_hitbox = {game[i],game[i+1]+game[i+2],textures.pipe.width*scale,textures.pipe.height*scale};
            Rectangle upper_pipe_hitbox = {game[i],game[i+1]-textures.pipe.height*scale,textures.pipe.width*scale,textures.pipe.height*scale};
            DrawRectangleLinesEx(lower_pipe_hitbox, 2, RED);
            DrawRectangleLinesEx(upper_pipe_hitbox, 2, RED);
            i += 4;
        }

        //Base
        Rectangle base_hitbox = {0.0f,(float)(screenHeight-textures.base.height*scale/2.0f),(float)(screenWidth),(float)(textures.base.height*scale/2.0f)};
        DrawRectangleLinesEx(base_hitbox, 2, RED);

        //Top
        Rectangle top_hitbox = {0.0f,-10.0f,(float)(screenWidth),12.0f};
        DrawRectangleLinesEx(top_hitbox, 2, RED);

    }

    
    EndDrawing();
}

vector<int> menu(Textures& textures){
    int bgpos = 0;
    int basepos = 0;
    
    while (!WindowShouldClose()){
        BeginDrawing();
        ClearBackground(RAYWHITE);
        //Draw Top&Bottom
        drawbg(textures, bgpos);
        drawbase(textures, basepos);
        //Draw Tutorial Overlay
        float msgheight = ((float)screenHeight-textures.base.height*scale/2.0f)*0.8f;
        float msgwidth = msgheight/textures.msg.height*textures.msg.width;
        DrawTexturePro(textures.msg,get_source(textures.msg),{screenWidth/3-0.5f*msgwidth,msgheight/8,msgwidth,msgheight},{0,0},0.0f,WHITE);
        
        EndDrawing();

        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
            break;
        }

        //Scroll
        bgpos = updatebg(textures,bgpos);
        basepos = updatebase(textures,basepos);
    }
    return {basepos,bgpos};
}



//MAIN
int main() {
    //SETUP
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    SetConfigFlags(FLAG_VSYNC_HINT);
    screenWidth = 1920;
    screenHeight = 1030;
    InitWindow(screenWidth,screenHeight,"Flappybird");
    Image icon = LoadImage("assets/icon.png");
    SetWindowIcon(icon);
    SetTargetFPS(60);
    Textures textures;
    bgscale = (screenHeight+textures.base.height/2.0f)/textures.bg.height;
    //Get Highscore
    int highscore;
    ifstream file("highscore.txt");
    if (file.good()){
        if (!(file >> highscore)) highscore = 0;
    } else highscore = 0;
    file.close();




    //Game-Loop
    while (!WindowShouldClose()){
        //Menu
        vector<int> pos = menu(textures);
        
        //Newgame
        vector<int> game;
        game = newgame(pos[0],pos[1]);
        
        //GAME
        while (!WindowShouldClose() && !game[4]) {
            game = update(game,IsMouseButtonPressed(MOUSE_LEFT_BUTTON),textures);
            drawgame(textures, game, highscore);
            checkdebugtoggle();
            
        }
        double deathtime = GetTime();
        
        //Update highscore
        if (game[3] > highscore) highscore = game[3];
        SetTargetFPS(10);
        //Death
        while (!WindowShouldClose() && !(IsMouseButtonPressed(MOUSE_LEFT_BUTTON) && GetTime()-deathtime>1.0)){
            drawgame(textures, game, highscore);
            checkdebugtoggle();
        }
        SetTargetFPS(60);
    }
    
    //END
    UnloadImage(icon);
    CloseWindow();
    //Save
    ofstream file2("highscore.txt");
    file2 << highscore;
    file2.close();
    return 0;
}

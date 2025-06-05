#include <iostream>
#include <cmath>
#include <imgui/imgui.h>
#include <imgui/imgui_impl_sdl2.h>
#include <imgui/imgui_impl_sdlrenderer2.h>
#include <SDL2/SDL.h>
#include <vector>
#include <random>
#include <windows.h> // Include for Sleep function
using namespace std;
using namespace ImGui;

int count = 0;
int antCounter = 0;
int foodCounter = 0;
int caveCounter = 0;
float valueRef = 0;
float speedParameter = 1;
// Function to calculate the dot product of two vectors given by their coordinates
float dotProduct(float x1, float y1, float x2, float y2) {
    return x1 * x2 + y1 * y2;
}

// Function to calculate the magnitude of a vector given by its coordinates
float magnitude(float x, float y) {
    return std::sqrt(x * x + y * y);
}

// Function to calculate the angle θ in degrees between two points
float calculateAngle(float x1, float y1, float x2, float y2) {
    // Calculate the dot product
    float dot = dotProduct(x1, y1, x2, y2);
    
    // Calculate the magnitudes
    float magA = magnitude(x1, y1);
    float magB = magnitude(x2, y2);

    // Calculate the cosine of the angle
    float cosTheta = dot / (magA * magB);

    // Clamp the value to avoid out-of-range errors with acos

    // Calculate the angle in radians and convert to degrees
    float angleRadians = std::acos(cosTheta);
    float angleDegrees = angleRadians * (180.0 / M_PI);

    if (x2<0) {angleDegrees = 360-angleDegrees;}

    return angleDegrees;
}

float degreesToRadians(float degrees) {
    return degrees * (M_PI / 180.0); // M_PI is a constant for π
}

float l2Distance(float x1, float y1, float x2, float y2) {
    return std::sqrt(std::pow(x2 - x1, 2) + std::pow(y2 - y1, 2));
}

const int width=600, height=600;
void drawCircle(SDL_Renderer *renderer, int centerX, int centerY, int radius) {
    for (int w = 0; w < radius * 2; w++) {
        for (int h = 0; h < radius * 2; h++) {
            int dx = radius - w; // horizontal offset
            int dy = radius - h; // vertical offset
            if ((dx * dx + dy * dy) <= (radius * radius)) {
                SDL_RenderDrawPoint(renderer, centerX + dx, centerY + dy);
            }
        }
    }
}

void clearRenderer(SDL_Renderer *renderer){
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255); // Set draw color to white
    SDL_RenderClear(renderer);
}



class Ant{
  public:
    int id = antCounter++;
    float x=0;
    float y=0;
    float speed = speedParameter;
    float direction=0; //angle starting from north
    string type = "ant";
    string target;
    float foodDistance = 500;
    float caveDistance = 500;

    Ant(){
      this->x=100;
      this->y=100;
      this->target = "food";
    }

    Ant(float x,float y){
      this->x=x;
      this->y=y;
      this->target = "food";
    }

    void setCoord(float x,float y){
      this->x=x;
      this->y=y;
    }

    bool outOfRange(float x,float y){
      
      if ((x>500)||(x<0)||(y>500)||(y<0)){
        //cout<<"YES"<<this->direction<<endl;
        return true;
      }
      else return false;
    }

    void move(float x,float y){
      this->caveDistance+=1*speedParameter;//this->speed;
      this->foodDistance+=1*speedParameter;//this->speed;
      this->x+=x;
      this->y+=y;
    }
    void move(){
      
      //cout<<"id "<<this->id<<" "<<this->direction<<endl;
      //cout<<"x"<<this->x<<" y"<<this->y<<endl;
      float futureX=this->x + sin(degreesToRadians(direction))*speedParameter;//this->speed;
      float futureY = this->y - cos(degreesToRadians(direction))*speedParameter;//this->speed;
      //cout<<"X "<<sin(degreesToRadians(direction))*this->speed<<" "<<"y "<<-cos(degreesToRadians(direction))*this->speed<<endl;
      if (this->outOfRange(futureX,futureY)){
        this->direction = this->direction-180;
      } else {
        this->caveDistance+=this->speed;
        this->foodDistance+=this->speed;
        this->setCoord(futureX,futureY);
      }
    }

    void randomDirection(std::mt19937& eng){
      std::uniform_int_distribution<> distrInt(1, 360);
      this->direction+=distrInt(eng);
      if (this->direction>360) this->direction-=360;
    }
};

vector<Ant> findCollision(Ant& ant, vector<Ant>& antList){
  for (Ant otherAnt:antList){
    if (ant.id!=otherAnt.id)
    if (l2Distance(ant.x,ant.y,otherAnt.x,otherAnt.y)<10){
      //count++;
    }
  }
  return antList;
}

float calculateAntAngle(Ant ant1,Ant ant2){
  return calculateAngle(0,-1,ant1.x-ant2.x,ant1.y-ant2.y);
}

// Unclear whether add_distance = scream_distance (converge worse) or distance (converge better)
void shareMessage(vector<Ant>& antList){
  int scream_distance = 50;
  for (Ant& ant:antList){
    if (ant.type == "scout_ant") continue;
    for (Ant& otherAnt:antList){
      float distance = l2Distance(ant.x,ant.y,otherAnt.x,otherAnt.y);
      int add_distance = distance;

      if ((ant.id!=otherAnt.id)&&(distance<scream_distance)){
        if (otherAnt.caveDistance+scream_distance < ant.caveDistance){
          count++;
          //cout<<otherAnt.caveDistance<<" "<<distance<<" "<<ant.caveDistance<<endl;
          ant.caveDistance = otherAnt.caveDistance+add_distance;
          if (ant.target=="cave"){
            //cout<<"change angle "<<calculateAngle(otherAnt.x,otherAnt.y,ant.x,ant.y)<<endl;
            ant.direction = calculateAntAngle(otherAnt,ant);
            //cout<<"new direction"<<ant.direction<<endl;
          }
        }

        if (otherAnt.foodDistance+scream_distance < ant.foodDistance){
          ant.foodDistance = otherAnt.foodDistance+add_distance;
          if (ant.target=="food"){
            //cout<<"change angle "<<calculateAngle(ant.x,ant.y,otherAnt.x,otherAnt.y)<<endl;
            ant.direction = calculateAntAngle(otherAnt,ant);
            //cout<<"new direction"<<ant.direction<<endl;

          }
        }

      }
    }
  }
}

void reachTarget(Ant& ant, vector<Ant>& targetList){
  int target_distance = 20;
  for (Ant& target:targetList){
    if (l2Distance(ant.x,ant.y,target.x,target.y)<target_distance){
      if (target.type==ant.target){
        //count++;
        ant.direction+=180;
        if (ant.direction > 360)
          ant.direction-=360;

        if (target.type=="food") {
          ant.target="cave";
          ant.foodDistance=0;
          foodCounter++;
        }
        if (target.type=="cave") {
          ant.target="food";
          ant.caveDistance=0;
          caveCounter++;
        }
      }
    }
  }
}


void drawAnt(SDL_Renderer *renderer,Ant ant,int radius){
  if ((ant.type == "ant")&&(ant.target == "food"))
    SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255); // Set draw color to red
  if ((ant.type == "ant")&&(ant.target == "cave"))
    SDL_SetRenderDrawColor(renderer, 0, 0, 255, 255); // Set draw color to red
  if (ant.type == "cave")
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255); // Set draw color to red
  if (ant.type == "food")
    SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255); // Set draw color to red
  if (ant.type == "scout_ant")
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255); // Set draw color to black
  
  drawCircle(renderer, ant.x, ant.y, radius); // Draw the circle at (400, 300) with radius 100
}

int main(int argc, char* argv[]){
    SDL_Init(SDL_INIT_EVERYTHING);
    SDL_Window* win = SDL_CreateWindow("GAME",
                                       SDL_WINDOWPOS_CENTERED,
                                       SDL_WINDOWPOS_CENTERED,
                                       500, 500, 0);
    SDL_Window* win1 = SDL_CreateWindow("bar",
                                       SDL_WINDOWPOS_CENTERED,
                                       SDL_WINDOWPOS_CENTERED,
                                       500, 200, 0);


    SDL_Renderer *renderer = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
    SDL_Renderer *renderer1 = SDL_CreateRenderer(win1, -1, SDL_RENDERER_ACCELERATED);
    SDL_Event windowEvent;

IMGUI_CHECKVERSION();
ImGui::CreateContext();
ImGuiIO& io = ImGui::GetIO(); (void)io;
ImGui_ImplSDL2_InitForSDLRenderer(win1,renderer1);
ImGui_ImplSDLRenderer2_Init(renderer1);




    Ant cave = Ant(250,400);
    cave.type = "cave";
    Ant food = Ant(300,100);
    food.type = "food";

    // Ant ant1 = Ant(100,100);
    // Ant ant2 = Ant(300,300);
    // Ant ant3 = Ant(0,0);
    // Ant ant4 = Ant(300,300);
    // Ant ant5 = Ant(300,300);
    // Ant ant6 = Ant(300,300);
    // Ant ant7 = Ant(300,300);
    // vector<Ant> antList = {ant1,ant2,ant3,ant4,ant5,ant6,ant7};

    vector<Ant> antList;
    for (int i=0;i<200;i++){
      antList.push_back(Ant());
    }
    for (int i=0;i<50;i++){
      Ant scout_ant;
      scout_ant.type = "scout_ant";
      antList.push_back(scout_ant);
    }
    // Ant ant1 = Ant(100,150);
    // Ant ant2 = Ant(1,200);
    // ant1.direction = 180;
    // ant2.direction = 135;
    // ant2.foodDistance = 0;
    // vector<Ant> antList = {ant1,ant2};

    vector<Ant> targetList = {cave,food};


    std::random_device rd;  // Obtain a random number from hardware
    std::mt19937 eng(rd()); // Seed the generator

    // Generate a random integer in a specified range (e.g., 1 to 100)

    unsigned long long time = 0;
    while (true){

ImGui_ImplSDLRenderer2_NewFrame();
ImGui_ImplSDL2_NewFrame();
ImGui::NewFrame();
Begin("test");
ImGui::SliderFloat("Placeholder here1", &speedParameter, 0.0f, 5.0f);
ImGui::SliderFloat("Placeholder here2 (same label will have same control handler)", &(targetList[0].x), 0.0f, 300.0f);
ImGui::SliderFloat("Placeholder here3 (same label will have same control handler)", &(targetList[0].y), 0.0f, 300.0f);

Text("Hello I am gui guys :D");
End();
Render();

        //Sleep(1);
        cout<<"Time: "<<time<<endl;
        time++;
        clearRenderer(renderer);
        clearRenderer(renderer1);


        if (time==200){
          for (Ant& ant:antList) ant.randomDirection(eng);
        }

        if ((time%200)==0){
          for (Ant& ant:antList){
            if (ant.type=="ant") continue;
            ant.randomDirection(eng);
          } 
        }

        //cout<<ant2.x-ant1.x<<" "<<ant2.y-ant1.y<<" "<<calculateAngle(0,-1,ant2.x-ant1.x,ant2.y-ant1.y);
        //cout<<ant1.x-ant2.x<<" "<<ant1.y-ant2.y<<" "<<calculateAngle(0,-1,ant1.x-ant2.x,ant1.y-ant2.y);



        shareMessage(antList);
        for (Ant& ant:antList) ant.move();
        for (Ant& ant:antList) findCollision(ant,antList);
        for (Ant& ant:antList) reachTarget(ant,targetList);
        //for (Ant& ant:antList) cout<<"direction: "<<ant.id<<" "<<ant.direction<<endl;
        for (Ant& ant:antList) drawAnt(renderer,ant,5);
        for (Ant& ant:targetList) drawAnt(renderer,ant,10);
        ImGui_ImplSDLRenderer2_RenderDrawData(GetDrawData(),renderer1);
        SDL_RenderPresent(renderer);
        SDL_RenderPresent(renderer1);

        if (SDL_PollEvent(&windowEvent)){
            if (SDL_QUIT == windowEvent.type){
                break;
            }
            ImGui_ImplSDL2_ProcessEvent(&windowEvent);
        }
    }
ImGui_ImplSDLRenderer2_Shutdown();
ImGui_ImplSDL2_Shutdown();
ImGui::DestroyContext();

cout<<"FOOD: "<<foodCounter<<endl;
cout<<"CAVE: "<<caveCounter<<endl;
return 0;
}
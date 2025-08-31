#include <iostream>
#include <cmath>
#include <imgui/imgui.h>
#include <imgui/imgui_impl_sdl2.h>
#include <imgui/imgui_impl_sdlrenderer2.h>
#include <SDL2/SDL.h>
#include <vector>
#include <random>
#include <windows.h> // Include for Sleep function
#include "logging.cpp"
#include <memory>

using namespace std;
using namespace ImGui;
#define debug(x) ;
//cout << "[DEBUG] " << #x << " = " << (x) << endl


int count = 0;
int antCounter = 0;
int foodCounter = 0;
int caveCounter = 0;
float valueRef = 0;
float speedParameter = 1;
float scream_distance = 70;
const int windowSize = 500;
char wall[windowSize][windowSize];
int by_wall_mode = 1;


float normalizeAngle(float angle) {
    float result = fmod(angle, 360.0f);
    if (result < 0) {
        result += 360.0f;
    }
    return result;
}

inline float normalizeAngleSimple(float angle) {
  if (angle>360.0f) return angle-360.0f;
}

// Function to calculate the dot product of two vectors given by their coordinates
float dotProduct(float x1, float y1, float x2, float y2) {
    return x1 * x2 + y1 * y2;
}

// Function to calculate the magnitude of a vector given by its coordinates
float magnitude(float x, float y) {
    return std::sqrt(x * x + y * y);
}

float calculateAngle(float x1, float y1, float x2, float y2) {
    // For directional angle, use atan2
    float angleRadians = std::atan2(y2, x2) - std::atan2(y1, x1);
    float angleDegrees = angleRadians * (180.0 / M_PI);
    
    // Normalize to 0-360 range
    if (angleDegrees < 0) {
        angleDegrees += 360.0f;
    }
    
    return angleDegrees;
}

float degreesToRadians(float degrees) {
    return degrees * (M_PI / 180.0); // M_PI is a constant for π
}

float l2Distance(float x1, float y1, float x2, float y2) {
    return std::sqrt(std::pow(x2 - x1, 2) + std::pow(y2 - y1, 2));
}

bool within_map(int x, int y){
  return (x >= 0) && (x<windowSize) && (y>=0) && (y<windowSize);
}

void drawCircle(SDL_Renderer *renderer, int centerX, int centerY, int radius) {
    for (int w = 0; w < radius * 2; w++) {
        for (int h = 0; h < radius * 2; h++) {
            int dx = radius - w; // horizontal offset
            int dy = radius - h; // vertical offset
            if (((dx * dx + dy * dy) <= (radius * radius)) && within_map(centerX+dx, centerY+dy) && (wall[centerX+dx][centerY+dy]=='0')) {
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
    float foodDistance = windowSize;
    float caveDistance = windowSize;
    int by_wall_mode = 0;
    bool marked = false;
    shared_ptr<logging> log = std::make_shared<logging>(id);
    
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

    bool outOfRange(int x,int y){
      
      if ((x>windowSize)||(x<0)||(y>windowSize)||(y<0)){
        //cout<<"YES"<<this->direction<<endl;
        return true;
      }
      else return false;
    }

    bool hitWall(int x,int y){
      if (outOfRange(x,y)) return true;
      if (wall[x][y]=='b'){
        //cout<<"YES"<<this->direction<<endl;
        return true;
      }
      else return false;
    }

    bool canSafelyTurn(float newDirection, int steps = 5) {
        for (int i = 1; i <= steps; i++) {
            float testX = x + sin(degreesToRadians(newDirection)) * speedParameter * i;
            float testY = y - cos(degreesToRadians(newDirection)) * speedParameter * i;
            if (hitWall(testX, testY)) return false;
        }
        return true;
    }


    float calculateReflectionAngle(int currentX, int currentY, float futureX, float futureY) {
            
            //slant
            bool topdown = false, leftright = false, negative = false;
            this->log->file << this->id << " checking futures: " << futureX << " " << futureY << endl;
            this->log->file << "current coordinate: " << this->x << " " << this->y << endl;
            this->log->file << "current direction: " << this->direction << endl;
            // if ((futureX!=currentX)&&(futureY!=currentY)){
            //   if (hitWall(futureX, currentY)) {
            //     topdown = true;
            //   }
            //   if (hitWall(currentX, futureY)) {
            //     leftright = true;
            //   }
            // }
            // //vertical or horizontal
            // else {
            //   if (futureX!=currentX) {
            //     topdown = true;
            //   }
            //   if (futureY!=currentY) {
            //     leftright = true;
            //   }
            // }
              if (hitWall(futureX, currentY)) {
                topdown = true;
              }
              if (hitWall(currentX, futureY)) {
                leftright = true;
              }


            //if 1. both topdown and leftright, or 2. both dont exist 
            if (topdown == leftright){
              this->log->file << "slant" << endl;
                return normalizeAngleSimple(this->direction+180);
            }
            else if (topdown) {
              float vec = 360;
              float angle_difference = vec-this->direction;
              this->log->file << "angle difference: " << angle_difference << endl;
              if (angle_difference>180) angle_difference-=180;
              this->log->file << "topdown" << endl;
              this->log->file << "from " << this->direction << "to " << normalizeAngleSimple(this->direction + 2* angle_difference) << endl;
              return  normalizeAngleSimple(this->direction + 2* angle_difference);
            }
            else if (leftright) {
              float vec = 270;
              float angle_difference = vec-this->direction;
              this->log->file << "angle difference: " << angle_difference << endl;
              if (angle_difference>180) angle_difference-=180;
              this->log->file << "leftright" << endl;
              this->log->file << "from " << this->direction << "to " << normalizeAngle(this->direction + 2* (angle_difference)) << endl;
              return normalizeAngle(this->direction + 2* (angle_difference));
            }
            this->log->file << "not any match in barrier pattern" << endl;
            return this->direction;
    }


    void move(float x,float y){
      this->caveDistance+=1*speedParameter;//this->speed;
      this->foodDistance+=1*speedParameter;//this->speed;
      this->x+=x;
      this->y+=y;
    }
    void move(){
      
      // cout<<"id "<<this->id<<" "<<this->direction<<endl;
      // cout<<"x"<<this->x<<" y"<<this->y<<endl;
      float futureX=this->x + sin(degreesToRadians(direction))*speedParameter;//this->speed;
      float futureY = this->y - cos(degreesToRadians(direction))*speedParameter;//this->speed;
      // debug(futureX);
      // debug(futureY);
      this->log->file << futureX << " " << futureY << endl;

      // cout<<"x"<<this->x<<" y"<<this->y<<endl;
      // cout<<"X "<<sin(degreesToRadians(direction))*this->speed<<" "<<"y "<<-cos(degreesToRadians(direction))*this->speed<<endl;
      
      // handle collision on boundary (out of range) and collision on wall
      if (this->hitWall(futureX,futureY)){

        //wall mode, check whether ignoring each X or Y movment will hit wall.
        if (this->by_wall_mode==1) {
          // direction = get_available_by_wall_direction();
          bool ignore_y_walkable = !this->hitWall(futureX, this->y);
          bool ignore_x_walkable = !this->hitWall(this->x, futureY);
          
          if (ignore_x_walkable) this->log->file<<"ignore x walkable!"<<endl;
          if (ignore_y_walkable) this->log->file<<"ignore y walkable!"<<endl;

          if (ignore_y_walkable) {
            this->setCoord(this->x+(futureX - this->x >0? 1:-1), this->y);
          }
          else if (ignore_x_walkable){
            this->setCoord(this->x, this->y+(futureY - this->y >0? 1:-1));
          } 
          if (!ignore_x_walkable && !ignore_y_walkable) {
            this->direction = calculateReflectionAngle(this->x, this->y, futureX,futureY);  
          }
            
        } else {
          this->direction = calculateReflectionAngle(this->x, this->y, futureX,futureY);
        }
      } else {
        this->caveDistance+=this->speed;
        this->foodDistance+=this->speed;
        this->setCoord(futureX,futureY);
      }

      this->by_wall_mode = 0;
    }

    void randomDirection(std::mt19937& eng){
      std::uniform_int_distribution<> distrInt(1, 360);
      this->direction+=distrInt(eng);
      if (this->direction>360) this->direction-=360;
    }
};

    
bool blocked(Ant ant, Ant otherAnt){
  return 
    (wall[(int)(ant.x+otherAnt.x)/2][(int)(ant.y+otherAnt.y)/2] == 'b')
    || (wall[(int)(3*ant.x+otherAnt.x)/4][(int)(3*ant.y+otherAnt.y)/4] == 'b')
    || (wall[(int)(ant.x+3*otherAnt.x)/4][(int)(ant.y+3*otherAnt.y)/4] == 'b');
}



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
  for (Ant& ant:antList){
    if (ant.type == "scout_ant") continue;
    for (Ant& otherAnt:antList){
      float distance = l2Distance(ant.x,ant.y,otherAnt.x,otherAnt.y);
      int add_distance = distance;

      if ((ant.id!=otherAnt.id)&&(distance<scream_distance)  
            // NOT a scout ant who just leave cave
            && (!(otherAnt.type == "scout_ant" && (otherAnt.caveDistance<50 || otherAnt.foodDistance<50)))
            // not having wall between
            &&(!blocked(ant, otherAnt))
          )
      {

        //update cave distance
        if ((otherAnt.caveDistance+scream_distance < ant.caveDistance))
        {
          count++;
          //cout<<otherAnt.caveDistance<<" "<<distance<<" "<<ant.caveDistance<<endl;
          ant.caveDistance = otherAnt.caveDistance+add_distance;
          if (ant.target=="cave"){
            //cout<<"change angle "<<calculateAngle(otherAnt.x,otherAnt.y,ant.x,ant.y)<<endl;
            
            float direction = calculateAntAngle(otherAnt,ant);
            float futureX=ant.x + sin(degreesToRadians(direction))*speedParameter;//this->speed;
            float futureY = ant.y - cos(degreesToRadians(direction))*speedParameter;//this->speed;
            ant.by_wall_mode = 1;

            // if (ant.canSafelyTurn(direction, 5))
            ant.direction = direction;
            //cout<<"new direction"<<ant.direction<<endl;
          }
        }
        
        // update food distance
        if ((otherAnt.foodDistance+scream_distance < ant.foodDistance))
        {
          ant.foodDistance = otherAnt.foodDistance+add_distance;
          if (ant.target=="food"){
            //cout<<"change angle "<<calculateAngle(ant.x,ant.y,otherAnt.x,otherAnt.y)<<endl;

            float direction = calculateAntAngle(otherAnt,ant);
            float futureX=ant.x + sin(degreesToRadians(direction))*speedParameter;//this->speed;
            float futureY = ant.y - cos(degreesToRadians(direction))*speedParameter;//this->speed;
            ant.by_wall_mode = 1;

            // if (!ant.hitWall(futureX, futureY))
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


void drawBlack(SDL_Renderer *renderer, int x, int y) {
  SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255); // Set draw color to black
  SDL_RenderDrawPoint(renderer, x, y);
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
  if (ant.marked)
    SDL_SetRenderDrawColor(renderer, 120, 120, 0, 255); // Set draw color to red
  
  drawCircle(renderer, ant.x, ant.y, radius); // Draw the circle at (400, 300) with radius 100
}


void handleGameClick(int x, int y, vector<Ant>& AntList){  
  float distance = 1<<10;
  int index = -1;
  for (int i=0;i<AntList.size();i++){
      
      // clear all markings
      AntList[i].marked = false;
      
      // find the new min
      float current_dist = l2Distance(AntList[i].x, AntList[i].y, x, y);
      if (current_dist < distance){
        distance = current_dist;
        index = i;
      }
  }

  if (index == -1){
    throw std::runtime_error("Cannot find ant that is smaller than a super large float");
  }

  AntList[index].marked = true;
  cout<<"Marking Ant number: "<<AntList[index].id<<endl;

}


int main(int argc, char* argv[]){

    int sleep_parameter = 0;
    if (argc > 1) {
        sleep_parameter = std::atoi(argv[1]);
    }

    SDL_Init(SDL_INIT_EVERYTHING);
    SDL_Window* win = SDL_CreateWindow("GAME",
                                       SDL_WINDOWPOS_CENTERED,
                                       SDL_WINDOWPOS_CENTERED,
                                       windowSize, windowSize, 0);
    SDL_Window* win1 = SDL_CreateWindow("bar",
                                       SDL_WINDOWPOS_CENTERED,
                                       SDL_WINDOWPOS_CENTERED,
                                       windowSize, 200, 0);


    SDL_Renderer *renderer = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
    SDL_Renderer *renderer1 = SDL_CreateRenderer(win1, -1, SDL_RENDERER_ACCELERATED);
    SDL_Event windowEvent;

IMGUI_CHECKVERSION();
ImGui::CreateContext();
ImGuiIO& io = ImGui::GetIO(); (void)io;
ImGui_ImplSDL2_InitForSDLRenderer(win1,renderer1);
ImGui_ImplSDLRenderer2_Init(renderer1);



    // Adding cave and food
    Ant cave = Ant(250,400);
    cave.type = "cave";
    Ant food = Ant(300,100);
    food.type = "food";

    //Adding 7 ants
    Ant ant1 = Ant(100,100);
    Ant ant2 = Ant(300,300);
    Ant ant3 = Ant(0,0);
    vector<Ant> antList = {ant1};

    // Adding 200 ants and scout ants
    for (int i=0;i<400;i++){
      antList.push_back(Ant());
    }
    // for (int i=0;i<100;i++){
    //   Ant scout_ant;
    //   scout_ant.type = "scout_ant";
    //   antList.push_back(scout_ant);
    // }

    // Adding special ants
    // Ant ant1 = Ant(100,150);
    // Ant ant2 = Ant(1,200);
    // ant1.direction = 180;
    // ant2.direction = 135;
    // ant2.foodDistance = 0;
    // vector<Ant> antList = {ant1,ant2};

    vector<Ant> targetList = {cave,food};
    for (int i=0;i<windowSize;i++){
      for (int j=0;j<windowSize;j++){
        wall[i][j] = '0';
      }
    }
    for (int i=0;i<windowSize/2;i++){
      for (int j = windowSize/2; j <= windowSize/2 + 20; j++){
        wall[i][j] = 'b';
        drawBlack(renderer,i, j);
      }
    }
    for (int i=windowSize/2;i<windowSize;i++){
      for (int j = windowSize/2-100; j <= windowSize/2 + 20 - 100; j++){
        wall[i][j] = 'b';
        drawBlack(renderer,i, j);
      }
    }
    std::random_device rd;  // Obtain a random number from hardware
    std::mt19937 eng(rd()); // Seed the generator

    // Generate a random integer in a specified range (e.g., 1 to 100)

/*
MAIN LOOP
*/ 


unsigned long long time = 0;
while (true) {

    Sleep(sleep_parameter);

    SDL_Event windowEvent;
    bool shouldQuit = false;
    
    // Handle ALL events in one place
    while (SDL_PollEvent(&windowEvent)) {
        // Check for quit first
        if (windowEvent.type == SDL_QUIT) {
            shouldQuit = true;
            break;
        }
        
        // Check for mouse clicks
        if (windowEvent.type == SDL_MOUSEBUTTONDOWN) {
            SDL_Window* clickedWindow = SDL_GetWindowFromID(windowEvent.button.windowID);
            
            if (clickedWindow == win) {
                int mouseX = windowEvent.button.x;
                int mouseY = windowEvent.button.y;
                printf("Game window clicked at: (%d, %d)\n", mouseX, mouseY);
                handleGameClick(mouseX, mouseY, antList);
            }
        }
        
        // Always let ImGui process events (it will ignore ones it doesn't need)
        ImGui_ImplSDL2_ProcessEvent(&windowEvent);
    }
    
    // Check if we should quit
    if (shouldQuit) break;

    // ImGui rendering
    ImGui_ImplSDLRenderer2_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();
    Begin("test");
    ImGui::SliderFloat("Placeholder here1", &speedParameter, 0.0f, 15.0f);
    ImGui::SliderFloat("Placeholder here2", &(targetList[0].x), 0.0f, 300.0f);
    ImGui::SliderFloat("Placeholder here3", &(targetList[0].y), 0.0f, 300.0f);
    Text("Hello I am gui guys :D");
    End();
    Render();

    // Your game logic
    if (time % 1000 == 0)
        cout << "Time: " << time << endl;
    time++;
    
    clearRenderer(renderer);
    clearRenderer(renderer1);
    for (int i=0;i<windowSize/2;i++){
      for (int j = windowSize/2; j <= windowSize/2 + 20; j++){
        drawBlack(renderer,i, j);
      }
    }
    for (int i=windowSize/2;i<windowSize;i++){
      for (int j = windowSize/2-100; j <= windowSize/2 + 20 - 100; j++){
        drawBlack(renderer,i, j);
      }
    }


    if (time == 50) {
         for (Ant& ant : antList) ant.randomDirection(eng);
        //for (Ant& ant : antList) ant.direction = 45;
      }

    if ((time % 200) == 0) {
        for (Ant& ant : antList) {
            if (ant.type == "ant") continue;
            ant.randomDirection(eng);
        }
    }

    shareMessage(antList);
    for (Ant& ant : antList) ant.move();
    for (Ant& ant : antList) findCollision(ant, antList);
    for (Ant& ant : antList) reachTarget(ant, targetList);
    for (Ant& ant : antList) drawAnt(renderer, ant, 5);
    for (Ant& ant : targetList) drawAnt(renderer, ant, 10);
    
    ImGui_ImplSDLRenderer2_RenderDrawData(GetDrawData(), renderer1);
    SDL_RenderPresent(renderer);
    SDL_RenderPresent(renderer1);
}
}
#include "gameMain.h"

#include <Textures.h>
#include <imgui.h>
#include <raylib.h>
#include <raymath.h>
#include <rlImGui.h>
#include <textureManager.h>

#include <iostream>

#include "assetManager.h"
#include "gameMap.h"
#include "helpers.h"
#include "randomStuff.h"
#include "savemap.h"
#include "strucutre.h"
#include "worldGen.h"

struct GameData {
  float posX = 100;
  float posY = 100;

  GameMap gameMap;
  GameMap backGroundMap;
  Structure copyStruct;

  int selectedBlock = Block::dirt;
  float cameraSpeed = 9.f;
  Camera2D camera = {};

  bool showImgui = false;
  Vector2 selectionStart = {};
  Vector2 selectionEnd = {};
  char saveName[100] = {};
} gameData;

TextureManager textureManager;
AssetManager assetManager;

bool initGame() {
#pragma region imgui
  rlImGuiSetup(true);

#pragma endregion
  assetManager.loadAll();

  generateWorld(gameData.gameMap, 1234);
  gameData.backGroundMap.create(gameData.gameMap.w, gameData.gameMap.h);

  gameData.camera.target = {100, 100};
  gameData.camera.rotation = 0.0f;
  gameData.camera.zoom = 30.0f;

  return true;
}

bool updateGame() {
  float deltaTime = GetFrameTime();

  // if delta time gets bigger than 5 frames per second keep the frame at that
  if (deltaTime > 1.f / 5) {
    deltaTime = 1 / 5.f;
  }

  gameData.camera.offset = {GetScreenWidth() / 2.0f, GetScreenHeight() / 2.0f};

  ClearBackground({75, 75, 150, 255});
  BeginMode2D(gameData.camera);

#pragma region keycontrols
  if (!gameData.showImgui) {
    if (IsKeyDown(KEY_A))
      gameData.camera.target.x -= gameData.cameraSpeed * deltaTime;
    if (IsKeyDown(KEY_D))
      gameData.camera.target.x += gameData.cameraSpeed * deltaTime;
    if (IsKeyDown(KEY_W))
      gameData.camera.target.y -= gameData.cameraSpeed * deltaTime;
    if (IsKeyDown(KEY_S))
      gameData.camera.target.y += gameData.cameraSpeed * deltaTime;
  }
  if (IsKeyReleased(KEY_F11)) gameData.showImgui = !gameData.showImgui;

#pragma endregion

  Vector2 worldPos = GetScreenToWorld2D(GetMousePosition(), gameData.camera);
  int blockX = (int)floor(worldPos.x);
  int blockY = (int)floor(worldPos.y);

#pragma region MouseControls
  if (!gameData.showImgui) {
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
      auto b = gameData.gameMap.getBloackSafe(blockX, blockY);

      if (b && b->type != 0) {
        *b = {};
      } else {
        auto bg = gameData.backGroundMap.getBloackSafe(blockX, blockY);
        if (bg) {
          *bg = {};
        }
      }
    }

    if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
      if (gameData.selectedBlock >= Block::dirtWall) {
        auto bg = gameData.backGroundMap.getBloackSafe(blockX, blockY);
        if (bg) {
          // Ensure we cast to the actual type of the field to avoid
          // invalid static_cast from int to Block (enum class or typedef)
          bg->type = static_cast<decltype(bg->type)>(gameData.selectedBlock);
        }
      } else {
        auto b = gameData.gameMap.getBloackSafe(blockX, blockY);
        if (b) {
          // Ensure we cast to the actual type of the field to avoid
          // invalid static_cast from int to Block (enum class or typedef)
          b->type = static_cast<decltype(b->type)>(gameData.selectedBlock);
        }
      }
    }
  }
#pragma endregion

  Vector2 topLeftView = GetScreenToWorld2D({0, 0}, gameData.camera);
  Vector2 bottomRightView = GetScreenToWorld2D(
      {(float)GetScreenWidth(), (float)GetScreenHeight()}, gameData.camera);

  int startXView = (int)floor(topLeftView.x - 1);
  int endXView = (int)ceilf(bottomRightView.x + 1);

  int startYView = (int)floor(topLeftView.y - 1);
  int endYView = (int)ceilf(bottomRightView.y + 1);

  startXView = Clamp(startXView, 0, gameData.gameMap.w - 1);
  endXView = Clamp(endXView, 0, gameData.gameMap.w - 1);

  startYView = Clamp(startYView, 0, gameData.gameMap.h - 1);
  endYView = Clamp(endYView, 0, gameData.gameMap.h - 1);

#pragma region bg_rendering
  for (int y = startYView; y < endYView; y++) {
    for (int x = startXView; x < endXView; x++) {
      auto& b = gameData.backGroundMap.getBlockUnsafe(x, y);

      if (b.type != Block::air && b.type >= Block::dirtWall) {
        float size = 1;
        float posx = x * size;
        float posy = y * size;
        std::ranlux24_base prng(posx * posy);
        int atlasY = getRandomInt(prng, 0, 3);
        printf("%d\n", atlasY);
        DrawTexturePro(assetManager.texturesWithWalls,
                       getTextureAtlas(b.type, atlasY, 32, 32),
                       {posx, posy, size, size}, {0, 0}, 0.0f, WHITE);
      }
    }
  }
  DrawRectangle(gameData.camera.target.x, gameData.camera.target.y, 1, 1, RED);

#pragma endregion

#pragma region foreground_rendering
  for (int y = startYView; y < endYView; y++) {
    for (int x = startXView; x < endXView; x++) {
      auto& b = gameData.gameMap.getBlockUnsafe(x, y);

      if (b.type != Block::air) {
        float size = 1;
        float posx = x * size;
        float posy = y * size;

        if (b.type != Block::air) {
          float size = 1;
          float posx = x * size;
          float posy = y * size;

          // Determine neighbor types safely (use safe accessor that returns
          // nullptr on OOB)
          auto leftPtr = gameData.gameMap.getBloackSafe(x - 1, y);
          auto rightPtr = gameData.gameMap.getBloackSafe(x + 1, y);
          auto topPtr = gameData.gameMap.getBloackSafe(x, y - 1);
          auto bottomPtr = gameData.gameMap.getBloackSafe(x, y + 1);
          using T = decltype(b.type);

          T leftType = leftPtr ? leftPtr->type : Block::air;
          T rightType = rightPtr ? rightPtr->type : Block::air;
          T topType = topPtr ? topPtr->type : Block::air;
          T bottomType = bottomPtr ? bottomPtr->type : Block::air;

          Texture& tex = (b.type == Block::woodLog)
                             ? assetManager.treeLog
                             : assetManager.texturesWithWalls;

          // Compute atlas index / coordinates in a single place
          Rectangle src;
          std::ranlux24_base prng(x * y);
          int atlasY = getRandomInt(prng, 0, 3);
          if (b.type == Block::woodLog) {
            int atlasIndex;
            if (bottomType != Block::woodLog && topType != Block::woodLog &&
                leftType != Block::leaves && rightType != Block::leaves) {
              atlasIndex = 7;
            } else if (topType == Block::leaves) {
              atlasIndex = 5;
            } else if (leftType == Block::leaves &&
                       rightType == Block::leaves) {
              atlasIndex = 1;
            } else if (leftType == Block::leaves) {
              atlasIndex = 3;
            } else if (rightType == Block::leaves) {
              atlasIndex = 2;
            } else if (topType != Block::woodLog) {
              atlasIndex = 6;
            } else if (bottomType != Block::woodLog) {
              atlasIndex = 4;
            } else {
              atlasIndex = 0;
            }
            src = getTextureAtlas(atlasIndex, atlasY, 32, 32);
          } else {
            src = getTextureAtlas(b.type, atlasY, 32, 32);
          }

          DrawTexturePro(tex, src, {posx, posy, size, size}, {0, 0}, 0.0f,
                         WHITE);
        }
      }
    }
  }
  DrawRectangle(gameData.camera.target.x, gameData.camera.target.y, 1, 1, RED);
  // Draw Selcted Block
  DrawTexturePro(assetManager.texturesWithWalls,
                 getTextureAtlas(gameData.selectedBlock, 0, 32, 32),
                 {(float)blockX, (float)blockY, 1, 1}, {0, 0}, 0.0f,
                 gameData.gameMap.getBloackSafe(blockX, blockY) ? WHITE : RED);

  // Draw Selection
  if (gameData.showImgui) {
    Rectangle rec;
    rec.x = gameData.selectionStart.x;
    rec.y = gameData.selectionStart.y;
    rec.width = gameData.selectionEnd.x - gameData.selectionStart.x;
    rec.height = gameData.selectionEnd.y - gameData.selectionStart.y;

    rec.width++;
    rec.height++;

    DrawRectangleLinesEx(rec, 0.1, {20, 101, 250, 145});
  }
  EndMode2D();
#pragma endregion

  DrawTexturePro(
      assetManager.frame,
      {0, 0, (float)assetManager.frame.width, (float)assetManager.frame.height},
      {(float)blockX, (float)blockY, 1, 1}, {0, 0}, 0.0f,
      gameData.gameMap.getBloackSafe(blockX, blockY) ? WHITE : RED);
  EndMode2D();

#pragma region imgui

  if (gameData.showImgui) {
    if (IsKeyPressed(KEY_ONE)) {
      gameData.selectionStart = Vector2{(float)blockX, (float)blockY};
    }
    if (IsKeyPressed(KEY_TWO)) {
      gameData.selectionEnd = Vector2{(float)blockX, (float)blockY};
    }

    if (IsKeyPressed(KEY_THREE)) {
      gameData.copyStruct.pasteIntoMap(gameData.gameMap,
                                       Vector2{(float)blockX, (float)blockY});
    }

    if (gameData.selectionStart.x > gameData.selectionEnd.x) {
      std::swap(gameData.selectionStart.x, gameData.selectionEnd.x);
    }
    if (gameData.selectionStart.y > gameData.selectionEnd.y) {
      std::swap(gameData.selectionStart.y, gameData.selectionEnd.y);
    }
  }
  if (gameData.showImgui) {
    float pickerWidth =
        Clamp(GetScreenWidth() * 0.30f, 220.0f, GetScreenWidth() * 0.5f);
    float pickerHeight =
        Clamp(GetScreenHeight() * 0.45f, 180.0f, GetScreenHeight() * 0.5f);
    ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(pickerWidth, pickerHeight), ImGuiCond_Once);
    ImGui::Begin("Block Picker", nullptr, ImGuiWindowFlags_HorizontalScrollbar);
    for (size_t i = 1; i < Block::BLOCKS_COUNT; i++) {
      ImGui::PushID(i);

      Rectangle src = getTextureAtlas(i, 0, 32, 32);
      ImVec2 uv0 = {src.x / assetManager.texturesWithWalls.width,
                    src.y / assetManager.texturesWithWalls.height};
      ImVec2 uv1 = {
          (src.x + src.width) / assetManager.texturesWithWalls.width,
          (src.y + src.height) / assetManager.texturesWithWalls.height};
      if (ImGui::ImageButton(
              (ImTextureID)(intptr_t)assetManager.texturesWithWalls.id,
              ImVec2(32.0f, 32.0f), uv0, uv1, -1, ImVec4(0, 0, 0, 0),
              ImVec4(1, 1, 1, 1))) {
        gameData.selectedBlock = i;
      }
      if ((i - 1) % 6 != 5) {  // 0-indexed, so button 6 is index 5
        ImGui::SameLine(0.0f, 4.0f);
      }

      ImGui::PopID();
    }
    ImGui::End();
    ImGui::SetNextWindowPos(ImVec2(10.0f, pickerHeight + 10.0f),
                            ImGuiCond_Always);
    ImGui::Begin("Camera contols", nullptr,
                 ImGuiWindowFlags_HorizontalScrollbar);
    ImGui::Text("FPS: %d", GetFPS());

    ImGui::SliderFloat("Camera speed", &gameData.cameraSpeed, 1.f, 100.f);
    ImGui::SliderFloat("Camera Zoom", &gameData.camera.zoom, 1.f, 100.f);

    if (ImGui::Button("Copy")) {
      gameData.copyStruct.copyFromMap(gameData.gameMap, gameData.selectionStart,
                                      gameData.selectionEnd);
    }

    ImGui::InputText("File Name", gameData.saveName, sizeof(gameData.saveName));

    if (ImGui::Button("Save to file")) {
      std::string path = RESOURCES_PATH "structures/";
      path += gameData.saveName;
      path += ".bin";

      saveBlockDataToFile(gameData.copyStruct.mapData, gameData.copyStruct.w,
                          gameData.copyStruct.h, path.c_str());
    }

    if (ImGui::Button("Load From file")) {
      std::string path = RESOURCES_PATH "structures/";
      path += gameData.saveName;
      path += ".bin";

      loadBlockDatafromFile(gameData.copyStruct.mapData, gameData.copyStruct.w,
                            gameData.copyStruct.h, path.c_str());
    }
    ImGui::End();
  }

#pragma endregion
  return true;
}

void closeGame() {
  rlImGuiShutdown();  // cleans up ImGui

  textureManager.UnloadAll();
  gameData = {};
  std::cout << "\n\nCLOSED!!!!!!!!!\n\n";
}
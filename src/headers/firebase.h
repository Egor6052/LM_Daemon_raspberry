#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

// Структура для зберігання завдання
struct TaskRequest {
    std::string firebase_id;
    std::string image_data_base64;
    std::string timestamp; 
};

extern std::string ANSI_RESET;
extern std::string ANSI_BLACK;
extern std::string ANSI_RED;
extern std::string ANSI_YELLOW;
extern std::string ANSI_BLUE;
extern std::string ANSI_WHITE;
extern std::string ANSI_GREEN;

bool connect_to_firebase();

void update_task_status(const std::string& firebase_id, const std::string& status);

// Повертає true, якщо знайдено нове завдання, і заповнює структуру 'task'.
bool getNewDataFromDB(TaskRequest& task);
std::string getBase64Data(const std::string& firebase_id);

std::string sendToLM(const std::string& image_data_base64);
void sendAnswerToDB(const std::string& firebase_id, const std::string& answer);

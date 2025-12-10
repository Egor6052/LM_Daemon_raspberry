#include <iostream>
#include <thread>
#include <chrono>
#include "headers/main-decl.h"
#include "headers/firebase.h"
#include "headers/Daemon.h"

int main() {
    Daemon daemon;
    daemon.addToStartup();

    if (!connect_to_firebase()) {
        std::cerr << "Unable to initialize Firebase connection!" << std::endl;
        return 1;
    }

    std::cout << "\nLoop Start!" << std::endl;

    while (true) {
        std::cout << "\n === " << getCurrentDateTime() << " ===" << std::endl;

        if (!ping_host("8.8.8.8")) {
            std::cerr << ANSI_RED << "Ping failed. Skipping task check." << ANSI_RESET << std::endl;
            std::this_thread::sleep_for(std::chrono::seconds(10));
            continue; 
        } 
        
        TaskRequest current_task;
        
       if (getNewDataFromDB(current_task)) {
            
            std::string prediction_result = sendToLM(current_task.image_data_base64);
            
            sendAnswerToDB(current_task.firebase_id, prediction_result);

        }

        std::this_thread::sleep_for(std::chrono::seconds(5)); 
    }

    return 0;
}
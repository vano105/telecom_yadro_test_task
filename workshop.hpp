#pragma once

#include <deque>
#include <string>
#include <vector>

struct Machine {
    int currentItem = -1;
    long long finishTime = -1;
    std::deque<int> queue;
    long long waitTime = 0;
};

class Workshop {
public:
    void load(const std::string& filename);
    void run();

private:
    int M = 0;
    int N = 0;
    int S = 0;
    int readyCount = 0;
    std::vector<std::vector<long long>> T;
    std::vector<int> itemType;
    std::vector<Machine> machines;

    int chooseMachine() const;
};

void stripCR(std::string& s);
void printErrorAndExit(const std::string& line);
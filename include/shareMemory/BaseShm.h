#pragma once
#include <iostream>
using namespace std;

class BaseShm {
public:
    BaseShm(int key);
    BaseShm(int key, int size);
    BaseShm(string name);
    BaseShm(string name, int size);
    void* mapShm();
    int unmapShm();
    int delShm();
    ~BaseShm();
    
private:
    int getShmId(key_t key, int shmSize, int flag);

private:
    int m_shmID;
protected:
    void* m_shmAddr = nullptr;
};
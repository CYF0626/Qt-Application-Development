#include <QCoreApplication>
#include <QThread>
#include <QSemaphore>
#include <iostream>
struct Buffer { int items[4]={0,0,0,0};QSemaphore empty{4},full{0};int sum=0; };
class Producer:public QThread {
    Buffer &b;
public:explicit Producer(Buffer &buffer):b(buffer){}
protected:void run() override {for(int i=0;i<20;++i){b.empty.acquire();b.items[i%4]=i+1;b.full.release();}}
};
class Consumer:public QThread {
    Buffer &b;
public:explicit Consumer(Buffer &buffer):b(buffer){}
protected:void run() override {for(int i=0;i<20;++i){b.full.acquire();b.sum+=b.items[i%4];b.empty.release();}}
};
int main(int argc,char **argv){QCoreApplication app(argc,argv);Buffer b;Producer producer(b);Consumer consumer(b);producer.start();consumer.start();producer.wait();consumer.wait();std::cout<<"produced=20 consumed=20 capacity=4 sum="<<b.sum<<" expected=210 result="<<(b.sum==210?"PASS":"FAIL")<<std::endl;return b.sum==210?0:1;}

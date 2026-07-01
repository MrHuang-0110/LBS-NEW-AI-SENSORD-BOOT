#include "main.h"

unsigned char write_buff(queue *q,unsigned char data)//入队
{
    if((q->rear+1)%buff_size==q->front)
    {
        return 0;
    }
    q->ring_buff[q->rear]=data;
    q->rear=(q->rear+1)%buff_size;
    q->lenth++;
    return 1;
}


unsigned char read_buff(queue *q,unsigned char *rdata)//出队
{
    if(q->rear==q->front)
    {
        return 0;
    }
    *rdata=q->ring_buff[q->front];
    q->front=(q->front+1)%buff_size;
    q->lenth--;
    return 1;
}

void init_buff(queue *q)
{
    q->front=0;
    q->rear=0;
    q->lenth=0;
}

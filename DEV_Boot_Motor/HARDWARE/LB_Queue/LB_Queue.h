#ifndef __LB_QUEUE_H
#define __LB_QUEUE_H



#define buff_size 200
 
typedef struct buff
{
    unsigned short front;
    unsigned short rear;
    unsigned short lenth;
    unsigned char ring_buff[buff_size];
}queue;

void init_buff(queue *q);//初始化
unsigned char read_buff(queue *q,unsigned char *rdata);//出队	
unsigned char write_buff(queue *q,unsigned char data);//入队


#endif

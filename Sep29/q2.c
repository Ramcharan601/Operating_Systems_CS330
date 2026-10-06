#define _GNU_SOURCE
#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<unistd.h>
#include<sys/types.h>
#include<sys/wait.h>
#include<pthread.h>
#include <sys/time.h>
static int cmp(const void* p1,const void*p2){
    if(*(const int *)p1>*(const int *)p2)return 1;
    if(*(const int *)p1<*(const int *)p2)return -1;
    return 0;
}
typedef struct{
    int * array;
    int start;
    int length;
} ThreadArg;

void* sort_thread(void*arg){
    ThreadArg*t=(ThreadArg*)arg;
    qsort(t->array + t->start,t->length,sizeof(int),cmp);
    return NULL;
}
int*merge(int *a,int n,int *b,int m){
    int *ans=(int*) malloc((m+n)*sizeof(int));
    int i=0;
    int j=0;
    int t=0;
    while(i<n && j<m){
        if(a[i]<b[j]){
            ans[t++]=a[i++];
        }
        else{
            ans[t++]=b[j++];
        }
    }
    while(i<n) ans[t++]=a[i++];
    while(j<m) ans[t++]=b[j++];
    return ans;
}


int main(int argc,char*argv[]){
    struct timeval tp_start,tp_end;
    FILE*stream;
    char*line=NULL;
    size_t size=0;
    ssize_t nread;
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <file> <num_threads>\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    stream=fopen(argv[1],"r");
    if (stream == NULL) {
        perror("fopen");
        exit(EXIT_FAILURE); 
    }
    int capacity=10000;
    int *arr = (int *)malloc(capacity * sizeof(int));
    int cnt = 0;
    char*str1,*str2,*token,*subtoken;
    char*saveptr1,*saveptr2;
    while ((nread=getline(&line,&size,stream)) != -1){
        for(str1=line; ; str1=NULL){
            token=strtok_r(str1,"\n",&saveptr1);
            if(token==NULL) break;
            for(str2=token; ; str2=NULL){
                subtoken= strtok_r(str2, " ", &saveptr2);
                if (subtoken == NULL) break;
                if(cnt>=capacity){
                    capacity*=2;
                    arr=(int*)realloc(arr,capacity*sizeof(int));
                }
                arr[cnt++]=atoi(subtoken);
            }
        }
    }
    
    int T=atoi(argv[2]);
    if(T<=0) T=1;
    pthread_t p[T];
    ThreadArg args[T];
    int base_size = cnt / T;
    int remainder = cnt % T;
    int current_start = 0;
    gettimeofday(&tp_start, NULL);

    for(int i=0;i<T;i++){
        args[i].array=arr;
        args[i].start=current_start;
        args[i].length=base_size+((i<remainder)?1:0);
        current_start+=args[i].length;
        int rc=pthread_create(&p[i],NULL,sort_thread,&args[i]);
        if(rc!=0){
            perror("pthread_create");
            exit(EXIT_FAILURE);
        }
    }

        // Wait for all threads
        for (int i = 0; i < T; i++) {
            pthread_join(p[i], NULL);
        }

        int *curr_merged=(int*) malloc(args[0].length*sizeof(int));
        for(int i=0;i<args[0].length;i++){
            curr_merged[i]=arr[i];
        }

        int curr_length=args[0].length;

        for(int i=1;i<T;i++){
            int*next_merged=merge(curr_merged,curr_length,arr+args[i].start,args[i].length);
            free(curr_merged);
            curr_merged=next_merged;
            curr_length+=args[i].length;
        }
        FILE*f=fopen("sorted.txt","w");
        if(f==NULL){
            perror("fopen output");
            exit(EXIT_FAILURE);
        }
        for(int i=0;i<curr_length;i++){
            fprintf(f,"%d ",curr_merged[i]);
        }
        fprintf(f,"\n");
        fclose(f);
        gettimeofday(&tp_end, NULL);
    
        // Cleanup final memory
        free(arr);
        free(curr_merged);

        long time_taken = (tp_end.tv_sec * 1000000 + tp_end.tv_usec) - 
                          (tp_start.tv_sec * 1000000 + tp_start.tv_usec);
        printf("Time: %ld microseconds\n", time_taken);

        return 0;
}

    

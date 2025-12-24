#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/wait.h>

#define BUFF_SIZE_NAME_FILES 512
#define SHARED_MEM_SIZE 65536 

int main()
{
    write(1, "File1?\nAnd File2?\n", sizeof("File1?\nAnd File2?\n"));
    char buff[BUFF_SIZE_NAME_FILES];
    read(0, buff, sizeof(char) * BUFF_SIZE_NAME_FILES);
    
    int sizenamefile1 = 0;
    int sizenamefile2 = 0;
    int i = 0;

    while ((i < BUFF_SIZE_NAME_FILES) && (strchr(" \n\t", buff[i]))) { i++; }
    if (i >= BUFF_SIZE_NAME_FILES) { 
        write(1, "Please, stop", sizeof("Please, stop")); 
        perror("too many spaces in name of file1 input.");
        exit(EXIT_FAILURE); 
    }
    while ((i < BUFF_SIZE_NAME_FILES) && (!strchr(" \n\t", buff[i]))) { i++; sizenamefile1++; }
    if (i >= BUFF_SIZE_NAME_FILES) { 
        write(1, "Please, stop", sizeof("Please, stop"));
        perror("too many signs in name of file1 input.");
        exit(EXIT_FAILURE);
    }
    char namefile1[sizenamefile1 + 1];
    strncpy(namefile1, buff + i - sizenamefile1, sizenamefile1);
    namefile1[sizenamefile1] = '\0';

    read(0, buff, sizeof(char) * BUFF_SIZE_NAME_FILES);
    i = 0;


    while ((i < BUFF_SIZE_NAME_FILES) && (strchr(" \n\t", buff[i]))) { i++; }
    if (i >= BUFF_SIZE_NAME_FILES) { 
        write(1, "Please, stop", sizeof("Please, stop")); 
        perror("too many spaces in name of file2 input.");
        exit(EXIT_FAILURE); 
    }
    while ((i < BUFF_SIZE_NAME_FILES) && (!strchr(" \n\t", buff[i]))) { i++; sizenamefile2++; }
    if (i >= BUFF_SIZE_NAME_FILES) { 
        write(1, "Please, stop", sizeof("Please, stop"));
        perror("too many signs in name of file2 input.");
        exit(EXIT_FAILURE);
    }
    char namefile2[sizenamefile2 + 1];
    strncpy(namefile2, buff + i - sizenamefile2, sizenamefile2);
    namefile2[sizenamefile2] = '\0';


    const char* shm_name1 = "/child1_shm";
    const char* shm_name2 = "/child2_shm";
    
    shm_unlink(shm_name1);
    shm_unlink(shm_name2);

    
    int shm_fd1 = shm_open(shm_name1, O_CREAT | O_RDWR, 0666);
    if (shm_fd1 == -1) {
        perror("shm_open1 failed");
        exit(EXIT_FAILURE);
    }
    if (ftruncate(shm_fd1, SHARED_MEM_SIZE) == -1) {
        perror("ftruncate1 failed");
        exit(EXIT_FAILURE);
    }
    
    int shm_fd2 = shm_open(shm_name2, O_CREAT | O_RDWR, 0666);
    if (shm_fd2 == -1) {
        perror("shm_open2 failed");
        exit(EXIT_FAILURE);
    }
    if (ftruncate(shm_fd2, SHARED_MEM_SIZE) == -1) {
        perror("ftruncate2 failed");
        exit(EXIT_FAILURE);
    }
    

    char* shm_ptr1 = mmap(NULL, SHARED_MEM_SIZE, PROT_WRITE, MAP_SHARED, shm_fd1, 0);
    char* shm_ptr2 = mmap(NULL, SHARED_MEM_SIZE, PROT_WRITE, MAP_SHARED, shm_fd2, 0);
    
    if (shm_ptr1 == MAP_FAILED || shm_ptr2 == MAP_FAILED) {
        perror("mmap failed");
        exit(EXIT_FAILURE);
    }
    
    strcpy(shm_ptr1, namefile1);
    strcat(shm_ptr1, "\n");
    
    strcpy(shm_ptr2, namefile2);
    strcat(shm_ptr2, "\n");
    
    int offset1 = strlen(namefile1) + 1;
    int offset2 = strlen(namefile2) + 1;
    
    int n_stroki = 0;


    while (strncmp(buff, "exit", 4) != 0) {
        read(0, buff, sizeof(char) * BUFF_SIZE_NAME_FILES);
        if (strncmp(buff, "exit", 4) == 0) {
                    break;
                }
                
        if (strchr(buff, '\n')) {
            n_stroki++;
        }
        
        int kolvo_buf = 0;
        for (int i = 0; i < BUFF_SIZE_NAME_FILES; i++) {
            kolvo_buf++;
            if (buff[i] == '\n') {
                break;
            }
        }
        
        char bufbuf[kolvo_buf];
        strncpy(bufbuf, buff, kolvo_buf);
        
       
        if (n_stroki % 2 == 0) {
            if (offset2 + kolvo_buf < SHARED_MEM_SIZE) {
                strcpy(shm_ptr2 + offset2, bufbuf);
                offset2 += kolvo_buf;
            } else {
                write(1, "Shared memory 2 overflow\n", sizeof("Shared memory 2 overflow\n"));
            }
        } else {
            if (offset1 + kolvo_buf < SHARED_MEM_SIZE) {
                strcpy(shm_ptr1 + offset1, bufbuf);
                offset1 += kolvo_buf;
            } else {
                write(1, "Shared memory 1 overflow\n", sizeof("Shared memory 1 overflow\n"));
            }
        }
    }
    
    if (offset1 < SHARED_MEM_SIZE) {
        shm_ptr1[offset1] = '\0';
    }
    if (offset2 < SHARED_MEM_SIZE) {
        shm_ptr2[offset2] = '\0';
    }
    
    write(1, "\n\n\n", sizeof("\n\n\n"));
    
    pid_t pid1 = fork();
    
    if (pid1 == 0) {
        close(shm_fd1);
        munmap(shm_ptr1, SHARED_MEM_SIZE);
        execlp("./child", "child", shm_name1, NULL);
        perror("execlp child1 failed");
        exit(EXIT_FAILURE);
    }
    
    pid_t pid2 = fork();
    
    if (pid2 == 0) {
        close(shm_fd2);
        munmap(shm_ptr2, SHARED_MEM_SIZE);
        execlp("./child", "child", shm_name2, NULL);
        perror("execlp child2 failed");
        exit(EXIT_FAILURE);
    }
    
    close(shm_fd1);
    close(shm_fd2);
    munmap(shm_ptr1, SHARED_MEM_SIZE);
    munmap(shm_ptr2, SHARED_MEM_SIZE);
    
    waitpid(pid1, NULL, 0);
    waitpid(pid2, NULL, 0);
    
    shm_unlink(shm_name1);
    shm_unlink(shm_name2);
    
    return 0;
}

#define BUFF_SIZE 256
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>

#define SHARED_MEM_SIZE 65536

int is_glass(char x)
{
    char* glass = "EeYyUuIiOoAa";
    for (int i = 0; i < 12; i++) {
        if (x == glass[i]) { return 1; }
    }
    return 0;
}

int main(int argc, char** argv)
{
    if (argc < 2) { 
        perror("smth wrong with child: need shared memory name"); 
        exit(EXIT_FAILURE); 
    }
    
    const char* shm_name = argv[1];
    
    int shm_fd = shm_open(shm_name, O_RDONLY, 0666);
    if (shm_fd == -1) {
        perror("shm_open failed in child");
        exit(EXIT_FAILURE);
    }
    
    char* shm_ptr = mmap(NULL, SHARED_MEM_SIZE, PROT_READ, MAP_SHARED, shm_fd, 0);
    if (shm_ptr == MAP_FAILED) {
        perror("mmap failed in child");
        exit(EXIT_FAILURE);
    }
    
    char namefile[256];
    int sizename = 0;
    while (shm_ptr[sizename] != '\n' && sizename < 255) {
        namefile[sizename] = shm_ptr[sizename];
        sizename++;
    }
    namefile[sizename] = '\0';
    
    int file_dest = open(namefile, O_WRONLY | O_CREAT | O_TRUNC, 
                         S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH);
    if (file_dest == -1) {
        perror("open file failed");
        exit(EXIT_FAILURE);
    }
    
    char write_buff[BUFF_SIZE];
    int i_write = 0;
    
    int data_start = sizename + 1;  
    int total_length = strlen(shm_ptr + data_start);
    
    for (int i = data_start; i < data_start + total_length; i++) {
        if (!is_glass(shm_ptr[i])) {
            write_buff[i_write] = shm_ptr[i];
            i_write++;
            
            if (i_write >= BUFF_SIZE - 1) {
                write_buff[i_write] = '\0';
                write(file_dest, write_buff, sizeof(char) * i_write);
                write(1, write_buff, sizeof(char) * i_write);
                i_write = 0;
            }
        }
    }
    
    if (i_write > 0) {
        write_buff[i_write] = '\0';
        write(file_dest, write_buff, sizeof(char) * i_write);
        write(1, write_buff, sizeof(char) * i_write);
    }
    
    close(file_dest);
    munmap(shm_ptr, SHARED_MEM_SIZE);
    close(shm_fd);
    
    return 0;
}

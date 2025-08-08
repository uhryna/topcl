#include <sys/resource.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <dirent.h>
#include <unistd.h>
#include <ncurses.h>
#include <string.h>
#define ARRAY_SIZE 1000
enum method {sort_pid, sort_name, sort_state, sort_cpu, sort_ram};


    struct info{
        int pid;
        char name[256];
        char state;
        float cpu;
        float ram;
    };
long get_total_memory_kb() {
    FILE* file = fopen("/proc/meminfo", "r");
    if (!file) return -1;

    long mem_total = 0;
    char label[32];
    fscanf(file, "%s %ld", label, &mem_total);
    fclose(file);
    return mem_total;  
}
void display(struct info *array, int total, int scroll_offset) {
    clear();
    mvprintw(0, 0, "PID     NAME                 STATE   CPU(s)   RAM(%%)");
    for (int j = scroll_offset; j < scroll_offset + LINES - 2 && j < total; j++) {
        mvprintw(j - scroll_offset + 1, 0, "%-7d %-20s %-7c %-8.2f %-6.2f",
                 array[j].pid, array[j].name, array[j].state,
                 array[j].cpu, array[j].ram);
    }
    mvprintw(LINES - 1, 0, "Press ↑/↓ to scroll, q to quit.");
    refresh();
}
int reading(struct info *array, long total_ram_kb){
      int i = 0;
      char path[64];
      long unsigned temp_utime, temp_stime;
      long int temp_rss;
        DIR* directory = opendir("/proc");
        struct dirent* dir; 
        while(dir = readdir(directory)){
            if(isdigit(dir->d_name[0])){
                array[i].pid = atoi(dir->d_name);
                snprintf(path, sizeof(path), "/proc/%d/stat", array[i].pid);
                FILE* fd = fopen(path, "r");
                fscanf(fd, "%d", &array[i].pid);
                fscanf(fd, "%s", array[i].name);
                fscanf(fd, " %c", &array[i].state);

                for (int i = 0; i < 10; ++i) {
                   fscanf(fd, "%*s");
                }
                fscanf(fd, " %lu %lu", &temp_utime, &temp_stime);
                for (int i = 0; i < 8; ++i) {
                  fscanf(fd, "%*s");
                }

                fscanf(fd, " %ld", &temp_rss);
                array[i].cpu = (temp_utime+temp_stime)/(double)sysconf(_SC_CLK_TCK);
                array[i].ram = (temp_rss * sysconf(_SC_PAGESIZE) / 1024.0) / total_ram_kb * 100.0;
                i++;
                fclose(fd);
            }
        }
        return i;
    }

int main() {
    

     long total_ram_kb = get_total_memory_kb(); 
    struct info* array = malloc(ARRAY_SIZE*sizeof(struct info));
    
    void sort();
    initscr();
    noecho();
    curs_set(FALSE);
  keypad(stdscr, TRUE);

  int scroll_offset = 0;
  int ch;
while (1) {
        int count = reading(array, total_ram_kb);

        if (scroll_offset > count - (LINES - 2)) scroll_offset = count - (LINES - 2);
        if (scroll_offset < 0) scroll_offset = 0;

        display(array, count, scroll_offset);

        ch = getch();
        if (ch == 'q') break;
        else if (ch == KEY_DOWN && scroll_offset < count - (LINES - 2)) scroll_offset++;
        else if (ch == KEY_UP && scroll_offset > 0) scroll_offset--;
    }

    endwin();
    free(array);

    return 0;
}

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h> 
#include <string.h>
#include <errno.h>//TODO: needed? 

#define INODECOUNT 1024
#define FILENAMELEN 32

// struct definitions 

struct dirEnt{
  uint32_t inodeNo;//inode no is name of file with filename's contents
  char filename[FILENAMELEN];//file name associated w inode no 
};

struct inodeEnt{
  uint32_t inodeNo;//inode no corresponding to a file/directory
  char type;//whether it is a file or directory 
};

//global variables
struct inodeEnt inode_list[INODECOUNT];//initialize list of inodes 
uint32_t curr_d_inode = 0;//current directory starts at 0

int find_free_inode(){
  for(int i = 0; i < INODECOUNT; i++){
    if(inode_list[i].type=='\0'){
      return i;//return the inode number not in use
    }
  }
  return 1025;//no free nodes (using a number more than max limit)
}

int add_dirent(uint32_t dir_inode, char *filename, uint32_t inode_added){
  char dir_name_str[16];
  sprintf(dir_name_str, "%u", dir_inode);
  FILE *dir_file = fopen(dir_name_str, "ab");
  if(!dir_file){
    perror("error opening directory file to write");//TODO: make everything have perror?
    return -1;
  }
  struct dirEnt new_entry;
  new_entry.inodeNo = inode_added;
  strncpy(new_entry.filename, filename, FILENAMELEN - 1);
  new_entry.filename[FILENAMELEN - 1] = '\0';

  if(fwrite(&new_entry, sizeof(struct dirEnt), 1, dir_file)!=1){
    perror("error writing directory entry");
    fclose(dir_file);
    return -1;
  }

  if(fclose(dir_file)!=0){
    perror("error closing directory file");
    return -1;
  }
  return 0;
}

int load_inodes_list() {
    FILE *file = fopen("inodes_list", "rb");
    if (file == NULL) {
        perror("File open error");
        return 1;
    }
    int i = 0;
    while (1) {
        uint32_t inodeNo;
        char type;

        size_t r1 = fread(&inodeNo, sizeof(uint32_t), 1, file);
        if (r1 != 1){
          if (ferror(file)) {//error check
                perror("Error reading inode number from inodes_list");
                fclose(file);
                return 1;
            }
            break;// reached end of file
        }
        size_t r2 = fread(&type, sizeof(char), 1, file);
        if (r2 != 1) {
            if (ferror(file)) {//error check
                perror("Error reading inode type from inodes_list");
                fclose(file);
                return 1;
            }
            fprintf(stderr, "No type for inode given");
            break;//end of file
        }
        if (i >= INODECOUNT) {
            fprintf(stderr, "Too many inodes in file");
            fclose(file);
            return 1;
        }
        if (inodeNo >= INODECOUNT || (type != 'f' && type != 'd')) {//TODO necessary?
            fprintf(stderr, "Skipping invalid inode: %u %c\n", inodeNo, type);
            continue;
        }

        inode_list[i].inodeNo = inodeNo;
        inode_list[i].type = type;
        i++;
    }
    fclose(file);
    return 0;
}
char *uint32_to_str(uint32_t i) {
    int length = snprintf(NULL, 0, "%u", i); 
    char *str = malloc(length + 1);//account for \0

    if (!str) {
        perror("malloc failed when converting uint32_t to string");
        return NULL;
    }
    snprintf(str, length + 1, "%u", i);
    return str;
    //caller responsibility to free str from heap
}

int save_inode_list() {
    FILE *file = fopen("inodes_list", "wb");
    if (file == NULL) {
        perror("File open error, could not open inodes_list");
        return 1;
    }
    for (int i = 0; i < INODECOUNT; i++) {
        if (inode_list[i].type == 'f' || inode_list[i].type == 'd') {
            // write inode number
            if (fwrite(&inode_list[i].inodeNo, sizeof(uint32_t), 1, file) != 1) {
                perror("Error writing inode number to inodes_list");
                fclose(file);
                return 1;
            }
            // write type
            if (fwrite(&inode_list[i].type, sizeof(char), 1, file) != 1) {
                perror("Error writing inode type to inodes_list");
                fclose(file);
                return 1;
            }
        }
    }
    if (fclose(file) != 0) {
        perror("Error closing inodes_list after writing");
        return 1;
    }
    return 0;
}



void ls_func(void){
    char dir_name_str[16];
    sprintf(dir_name_str, "%u", curr_d_inode);
    FILE *dir_file = fopen(dir_name_str, "rb");
    if (!dir_file) {
        perror("error opening current directory");
        return;
    }

    struct dirEnt entry;
    while (fread(&entry, sizeof(struct dirEnt), 1, dir_file) == 1) {
        printf("%u %s\n", entry.inodeNo, entry.filename);
    }
    fclose(dir_file);
}


void cd_func(char *name) {
    char dir_name_str[16];
    sprintf(dir_name_str, "%u", curr_d_inode);
    FILE *dir_file = fopen(dir_name_str, "rb");
    if (!dir_file) {
        perror("error opening current directory");
        return;
    }
    uint32_t entry_inodeNo;
    char entry_filename[32];
    uint32_t target_inode = 1025;
    while (fread(&entry_inodeNo, sizeof(uint32_t), 1, dir_file) == 1) {
        if (fread(entry_filename, sizeof(entry_filename), 1, dir_file) != 1) {
            fprintf(stderr, "error reading entry filename");
            break;
        }

        if (strcmp(entry_filename, name) == 0) {
            target_inode = entry_inodeNo;
            break;
        }
    }
    fclose(dir_file);

    if (target_inode != 1025 && target_inode < INODECOUNT && inode_list[target_inode].type == 'd') {
        curr_d_inode = target_inode;
    } else {
        fprintf(stderr, "'%s' is not a valid directory.\n", name);
    }
}


void touch_func(char *name) {

    char dir_name_str[16];
    sprintf(dir_name_str, "%u", curr_d_inode);
    FILE *dir_file = fopen(dir_name_str, "rb");
    if (!dir_file) {
        perror("error opening current directory for reading");//reading in current dir 
        return;
    }

    struct dirEnt entry;
    while (fread(&entry, sizeof(struct dirEnt), 1, dir_file) == 1) {
        if (strcmp(entry.filename, name) == 0) {
            fclose(dir_file);
            fprintf(stderr, "file '%s' already exists.\n", name);
            return;
        }
    }
    fclose(dir_file);

    int new_inode = find_free_inode();//get the next free inode index from inode_list
    if (new_inode == 1025) {
        fprintf(stderr, "no free inodes available.\n");
        return;
    }

    inode_list[new_inode].inodeNo = new_inode;//add inode for the file
    inode_list[new_inode].type = 'f';

    char new_filename_str[16];
    sprintf(new_filename_str, "%u", new_inode);//this is the string representation of the inode number
    FILE *new_file = fopen(new_filename_str, "w"); // Create the file
    if (!new_file) {
        perror("Error creating new file");
        inode_list[new_inode].type = '\0'; // mark inode as free on error
        return;
    }
    fprintf(new_file, "%s", name); // write the filename to the new file on actual system
    fclose(new_file);

    if (add_dirent(curr_d_inode, name, new_inode) == -1) {
        inode_list[new_inode].type = '\0'; // mark inode as free on error
    }
}

void mkdir_func(char *name){
  char dir_name_str[16];
  sprintf(dir_name_str, "%u", curr_d_inode);
  FILE *dir_file = fopen(dir_name_str, "rb");
  if(!dir_file){
    perror("error reading current directory");
    return;
  }
  struct dirEnt entry;
  while(fread(&entry, sizeof(struct dirEnt), 1, dir_file)==1){
    if(strcmp(entry.filename, name)==0){
      fclose(dir_file);
      fprintf(stderr, "directory %s already exists.\n", name);
      return;
    }
  }
  fclose(dir_file);
  int new_inode = find_free_inode();
  if(new_inode == -1){
    fprintf(stderr, "no free nodes available\n");
    return;
  }
  inode_list[new_inode].inodeNo = new_inode;
  inode_list[new_inode].type = 'd';
  char new_dirname_str[16];
  sprintf(new_dirname_str, "%u", new_inode);
  FILE *new_dir_file = fopen(new_dirname_str, "wb");//creating directory file
  if(!new_dir_file){
    perror("error creating new directory file");
    inode_list[new_inode].type = '\0';
    return;
  }
  struct dirEnt self_dir_entry;
  self_dir_entry.inodeNo = new_inode;
  strncpy(self_dir_entry.filename, ".", FILENAMELEN - 1);
  self_dir_entry.filename[FILENAMELEN - 1 ] = '\0';
  fwrite(&self_dir_entry, sizeof(struct dirEnt), 1, new_dir_file);

  struct dirEnt parent_dir_entry;
  parent_dir_entry.inodeNo = curr_d_inode;
  strncpy(parent_dir_entry.filename, "..", FILENAMELEN - 1);
  parent_dir_entry.filename[FILENAMELEN - 1] = '\0';
  fwrite(&parent_dir_entry, sizeof(struct dirEnt), 1, new_dir_file);

  fclose(new_dir_file);
  if(add_dirent(curr_d_inode, name, new_inode)== -1){
    inode_list[new_inode].type = '\0';
    //remove new dirname str from actual system? 
  }
}


void user_input(){
    char buffer[128];
    char command[16]; 
    char arg[128];

    while (1) {
        printf("> ");
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
            printf("\n");
            break;
        }
        //get rid of \n
        int i = 0;
        int j = 0;
        while(buffer[i]!='\n'){
            i++;//iterate until the newline
        }
        buffer[i]='\0';
        char *cmd = strtok(buffer, " ");
        char *arg1 = strtok(NULL, " ");
        char *arg2 = strtok(NULL, " "); // check for extra args

        if (cmd == NULL){
          fprintf(stderr, "no command given\n");
          continue;  
        } 

        // Check for argument count
        if (arg2 != NULL) {
            fprintf(stderr, "too many arguments given.\n");
            continue; //jump to beginning of loop
        }
        //calling command funcs 
        if (strcmp(cmd, "ls") == 0) {
            if(arg1 != NULL){
              fprintf(stderr, "ls does not take arguments\n");
              continue;
            }
            ls_func();
        } else if (strcmp(cmd, "cd") == 0) {
            if (arg1==NULL) {
                fprintf(stderr, "cd requires a directory name.\n");
                continue;
            }
            cd_func(arg1);
        } else if (strcmp(cmd, "mkdir") == 0) {
            if (arg1==NULL) {
                fprintf(stderr, "mkdir requires a name.\n");
                continue;
            }
      
            mkdir_func(arg1);
        } else if (strcmp(cmd, "touch") == 0) {
            if (arg1==NULL) {
                fprintf(stderr, "touch requires a name.\n");
                continue;
            }
            touch_func(arg1);
        } else if (strcmp(cmd, "exit") == 0) {
            if(arg1!=NULL){
              fprintf(stderr, "exit does not take arguments\n");
            }
            save_inode_list();
            break;
        } else {
            fprintf(stderr, "unknown command.\n");
        }
    }
}

        
  
int main(int argc, char **argv){
  if(argc!=2){
    fprintf(stderr, "Incorrect arguments, please enter a single directory name");
    return 1;//terminate program
  }
  //switch into directory given as argument
  if(chdir(argv[1]) != 0){
    perror("invalid directory");
    return 1;//terminate program
  }
  load_inodes_list();
  user_input();
  return 0;
}



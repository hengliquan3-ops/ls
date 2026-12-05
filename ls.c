#include<stdio.h>
#include<sys/stat.h>
#include<unistd.h>
#include<dirent.h>
#include<sys/ioctl.h>
#include<string.h>
#include<time.h>
#include<stdlib.h>
#include<locale.h>
#include<limits.h>
#include<pwd.h>
#include<grp.h>
DIR* open_file(const char*path){
    DIR*dir=opendir(path);
    if(dir==NULL){
        perror("opendir");
        return NULL;
    }
    return dir;
}

//ls_a
void ls_a(DIR*dir){
    struct dirent*entry;
    while((entry=readdir(dir))!=NULL){
        printf("%s ",entry->d_name);
    }
    printf("\n");
    closedir(dir);
}

//为了文件名
typedef struct{
    const char*path;
    struct stat st;
}CmdFile;

static int cmd_sort_time;
int cmp_cmd_file(const void*a,const void*b){
    const CmdFile*fa=a;
    const CmdFile*fb=b;
    if(cmd_sort_time) {
        if(fa->st.st_mtime>fb->st.st_mtime)return -1;
        if(fa->st.st_mtime<fb->st.st_mtime)return 1;
    }
    return strcoll(fa->path,fb->path);
}

//合并了三个结构体
typedef struct{
    char name[512];
    char display_str[1024];
    time_t mtime;
    struct stat st;
}FileInfo;

//收集文件
int shoujiwenjian(DIR*dir,const char*path,FileInfo **out,int hidden){
    struct dirent*entry;
    int count=0;
    int capacity=16;
    FileInfo*files=malloc((size_t)capacity*sizeof(*files));
    if(files==NULL){
        perror("malloc");
        return -1;
    }
    while((entry=readdir(dir))!=NULL){
        if(!hidden&&entry->d_name[0]=='.'){
            continue;
        }
        char fullpath[PATH_MAX];
        int n=snprintf(fullpath,sizeof(fullpath),"%s/%s",path,entry->d_name);
        if(n<0||(size_t)n>=sizeof(fullpath)){
            fprintf(stderr,"路径太长：%s\n",entry->d_name);
            continue;
        } 
        struct stat st;
        if(lstat(fullpath,&st)==-1){
            perror(fullpath);
            continue;
        }
        //加入扩容
        if(count==capacity){
            int new_capacity=capacity*2;
            FileInfo*temp=realloc(files,(size_t)new_capacity*sizeof(*files));
            if(temp==NULL){
                perror("realloc");
                free(files);
                return -1;
            }
            files=temp;
            capacity=new_capacity;
        }
        n=snprintf(files[count].display_str,
                     sizeof(files[count].display_str),"%s",entry->d_name);
        if (n < 0 ||(size_t)n >= sizeof(files[count].display_str)){
            fprintf(stderr, "文件名太长：%s\n", entry->d_name);
            continue;
        }
        n=snprintf(files[count].name,sizeof(files[count].name),"%s",entry->d_name);
        if(n<0||(size_t)n>=sizeof(files[count].name)){
        fprintf(stderr,"文件名太长:%s\n",entry->d_name);
        continue;
        }
        files[count].st=st;
        files[count].mtime=st.st_mtime;
        count++;
    }
    *out=files;//把申请到的数组出给——ls_sorted
    return count;
}

//比较时间
int cmp_time(const void *a,const void*b){
    const FileInfo*fa=a;
    const FileInfo*fb=b;
    if(fa->mtime>fb->mtime)return -1;
    if(fa->mtime<fb->mtime)return 1;
    return strcoll(fa->name,fb->name);
}
//bijiaoshouzimu
int cmp_file(const void*a,const void*b){
    const FileInfo*fa=a;
    const FileInfo*fb=b;
    return strcoll(fa->name,fb->name);//本来strcmp，与ls-r不fu，改为strcoll
}

//zhegewobuhuixieha
void zhuanhuanqi(mode_t mode,char str[]){
    strcpy(str,"----------");
    if(S_ISDIR(mode))str[0]='d';
    if(S_ISCHR(mode))str[0]='C';
    if(S_ISBLK(mode))str[0]='b';
    if(S_ISLNK(mode))str[0]='l';

    if (mode&S_IRUSR) str[1]='r';
    if (mode&S_IWUSR) str[2]='w';
    if (mode&S_IXUSR) str[3]='x';

    if (mode&S_IRGRP) str[4]='r';
    if (mode&S_IWGRP) str[5]='w';
    if (mode&S_IXGRP) str[6]='x';

    if (mode&S_IROTH) str[7]='r';
    if (mode&S_IWOTH) str[8]='w';
    if (mode&S_IXOTH) str[9]='x';
}

//添加颜色
void givecolor(const char*name,mode_t mode){
    const char*color=NULL;
    if(S_ISDIR(mode)){
        color="\033[1;34m";
    }else if(S_ISLNK(mode)){
        color="\033[1;36m";
    }else if(mode&(S_IXUSR|S_IXGRP|S_IXOTH)){
        color="\033[1;32m";
    }
    if(color!=NULL&&isatty(STDOUT_FILENO)&&getenv("NO_COLOR")==NULL){
        printf("%s%s\033[0m",color,name);
    }else{
        printf("%s",name);
    }
}
//格式输出--shizeweilemainhanshushuchu
void print_yi_file(const char*name,const struct stat*st,int inode,int blocks,int long_format){
    if(inode){
            printf("%llu ",(unsigned long long)st->st_ino);
    }
    if(blocks){
            printf("%ld ",(long)(st->st_blocks+1)/2);
    }
    if(long_format){
        char mode_str[11];
        zhuanhuanqi(st->st_mode,mode_str);
        struct passwd*pw=getpwuid(st->st_uid);
        struct group*gr=getgrgid(st->st_gid);
        char time_str[64]="?";
        struct  tm*tm_info=localtime(&st->st_mtime);
        if(tm_info!=NULL){
           strftime(time_str,sizeof(time_str),"%b %d %H:%M",tm_info);
        }
        printf("%s %3lu %-8s %-8s %8lld %s ",mode_str,(unsigned long)st->st_nlink,pw?pw->pw_name:"?",gr?gr->gr_name:"?",(long long)st->st_size,time_str);
        
    }
    givecolor(name,st->st_mode);
    printf("\n");
}



void ls_sorted(DIR*dir,const char*path,int hidden,int sort_time,int reverse,int inode,int blocks,int long_format){
    FileInfo *files=NULL;
    int count=shoujiwenjian(dir,path,&files,hidden);
    closedir(dir);
    if(count<0){
        return;
    }
    
    //paixu
    if(sort_time){
        qsort(files,count,sizeof(*files),cmp_time);
    }else{
        qsort(files,count,sizeof(*files),cmp_file);
    }
    if(reverse){
        for(int left=0,right=count-1;left<right;left++,right--){
            FileInfo temp=files[left];
            files[left]=files[right];
            files[right]=temp;
        }
    }
    if(long_format){
        long total_blocks=0;
        for(int i=0;i<count;i++){
            total_blocks+=files[i].st.st_blocks;
        }
        printf("总计 %ld\n",(total_blocks+1)/2);
        for(int i=0;i<count;i++){
            print_yi_file(files[i].display_str,&files[i].st,inode,blocks,long_format);
        }
        free(files);
        return;
    }
    int maxlen=0;
    long total_blocks=0;
    for(int i=0;i<count;i++){
        total_blocks+=files[i].st.st_blocks;
        if(inode||blocks){
        char name[1024];
        snprintf(name,sizeof(name),"%s",files[i].display_str);
        long file_blocks=(files[i].st.st_blocks+1)/2;
        int n;
        if(inode&&blocks){
            n=snprintf(files[i].display_str,sizeof(files[i].display_str),"%llu %ld %s",(unsigned long long)files[i].st.st_ino,file_blocks,name);
        }
        else if(inode){
            n=snprintf(files[i].display_str,sizeof(files[i].display_str),"%llu %s",(unsigned long long)files[i].st.st_ino,name);}
        else{
            n=snprintf(files[i].display_str,sizeof(files[i].display_str),"%ld %s",file_blocks,name);
        }
            if(n < 0||(size_t)n>=sizeof(files[i].display_str)){
            fprintf(stderr,"内容太长%s\n",name);
            free(files);
            return;
        }
    }
    int len=strlen(files[i].display_str);
        if(len>maxlen){
            maxlen=len;
        }
    }
    if(blocks){
        printf("总计 %ld\n",(total_blocks+1)/2);
    }   
    //shuchu
    struct winsize w={0};
    ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);
    int term_col=w.ws_col;
    if(term_col==0){
        term_col=80;
    }
    int maxkuan=maxlen+2;
    int maxlie=term_col/maxkuan;
    if(maxlie<1){
        maxlie=1;
    }
    int maxhang=(count+maxlie-1)/maxlie;
    for(int i=0;i<maxhang;i++){
        for(int j=0;j<maxlie;j++){
            int index=j*maxhang+i;
            if(index<count){
            const FileInfo*file=&files[index];
            int display_len=strlen(file->display_str);
            int name_len=strlen(file->name);
            int prefix_len=display_len-name_len;
            printf("%.*s",prefix_len,file->display_str);
            givecolor(file->name,file->st.st_mode);
            int spaces=maxkuan-display_len;
            if(spaces>0){
                printf("%*s",spaces,"");
            }
        }
        }
        printf("\n");
    }
    free(files);
}

//  为了R写的路径选择器！！！
int ls_walk(const char*path,int a,int t,int r,int i,int s,int l,int R){
    DIR *dir=open_file(path);
    if(dir==NULL){
        return 1;
    }
    if(R){
        printf("%s:\n",path);
    }
    ls_sorted(dir,path,a,t,r,i,s,l);
    if(!R){
        return 0;
    }
    dir=open_file(path);
    if(dir==NULL){
        return 1;
    }
    FileInfo*files=NULL;
    int count=shoujiwenjian(dir,path,&files,a);
    closedir(dir);
    if(count<0){
        return 1;
    }
    if(t){
        qsort(files,count,sizeof(*files),cmp_time);
    }else{
        qsort(files,count,sizeof(*files),cmp_file);
    }
    if (r){
        for(int left=0,right=count-1;left<right;left++,right--){
            FileInfo temp = files[left];
            files[left] = files[right];
            files[right] = temp;
        }
    }

    int status=0;
    for(int k=0;k<count;k++){
        if(strcmp(files[k].name,".")==0||strcmp(files[k].name,"..")==0){
            continue;
        }
        if(!S_ISDIR(files[k].st.st_mode)){
            continue;
        }
        char fullpath[PATH_MAX];
        int n=snprintf(fullpath,sizeof(fullpath),"%s/%s",path,files[k].name);
        if(n<0||(size_t)n>=sizeof(fullpath)){
            fprintf(stderr,"路径太长：%s\n",files[k].name);
            status=1;
            continue;
        }
        printf("\n");
        if(ls_walk(fullpath,a,t,r,i,s,l,R)!=0){
                status=1;
        }
        
    }
    free(files);
    return status;
}

int main(int argc,char*argv[]){
    setlocale(LC_COLLATE,"");//strcoll
    int opt;
    int flag_a=0;
    int flag_l=0;
    int flag_t=0;
    int flag_r=0;
    int flag_i=0;
    int flag_s=0;
    int flag_R=0;
    while((opt=getopt(argc,argv,"altrisR"))!=-1){
        switch(opt){
            case'a':
                flag_a=1;
                break;
            case'l':
                flag_l=1;
                break;
            case't':
                flag_t=1;
                break;
            case'r':
                flag_r=1;
                break;
            case'i':
                flag_i=1;
                break;
            case's':
                flag_s=1;
                break;
            case'R':
                flag_R=1;
                break;
            default:
                break;
        }
    }
    if(optind==argc){
        return ls_walk(".",flag_a,flag_t,flag_r,flag_i,flag_s,flag_l,flag_R);
    }
    
    int capacity=argc-optind;
    CmdFile*items=malloc((size_t)capacity*sizeof(*items));
    if(items==NULL){
        perror("malloc");
        return 1;
    }
    int status=0;
    int count=0;
    for(int j=optind;j<argc;j++){
        struct stat st;
        if(lstat(argv[j],&st)==-1){
            perror(argv[j]);
            status=1;
            continue;
        }
        items[count].path=argv[j];
        items[count].st=st;
        count++;
    }
    cmd_sort_time=flag_t;
    qsort(items,(size_t)count,sizeof(*items),cmp_cmd_file);
    if(flag_r){
        for(int left=0,right=count-1;left<right;left++,right--){
            CmdFile temp=items[left];
            items[left]=items[right];
            items[right]=temp;
        }
    }
    int file_count=0;
    int dir_count=0;
    for(int k=0;k<count;k++){
        if(S_ISDIR(items[k].st.st_mode)){
            dir_count++;
        }else{
            file_count++;
        }
    }
    //打开直接文件
    for(int k=0;k<count;k++){
        if(!S_ISDIR(items[k].st.st_mode)){
            print_yi_file(items[k].path,&items[k].st,flag_i,flag_s,flag_l);
        }
    }
    //展开目录
    int printed_dirs=0;
    for(int k=0;k<count;k++){
        if(!S_ISDIR(items[k].st.st_mode)){
           continue;
        }
    if (file_count>0||printed_dirs>0){
        printf("\n");
    }
    if (!flag_R&&(dir_count>1||file_count>0)){
        printf("%s:\n",items[k].path);
    }
    if (ls_walk(items[k].path,flag_a,flag_t,flag_r,flag_i,flag_s,flag_l,flag_R)!=0){
        status = 1;
    }
    printed_dirs++;
}
    free(items);
    return status;
}
// SPDX-License-Identifier: GPL-3.0-only
/* A single-client Wayland test sink. Single anonymous socketpair only.
 * Cairo draws real shm buffers. They are released unseen on commit.
 * No monitor, input, server socket path, session bus or network needed.
 */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#define CHECK(test) do { if (!(test)) { fprintf(stderr,"offscreen: %s failed (errno %d)\n",#test,errno); exit(125); } } while(0)
typedef uint32_t u32;
enum kind { ZERO, DISPLAY, REGISTRY, COMPOSITOR, SHM, OUTPUT, SEAT, WM,
            SUBCOMPOSITOR, DATA_MANAGER, SURFACE, REGION, POOL, BUFFER,
            CALLBACK, XDGSURFACE, TOPLEVEL, POSITIONER, POPUP, SUBSURFACE,
            DATA_SOURCE, DATA_DEVICE };
static const struct { const char *name; int version; } globals[]={
    [COMPOSITOR]={"wl_compositor",4}, [SHM]={"wl_shm",1},
    [OUTPUT]={"wl_output",3}, [SEAT]={"wl_seat",5},
    [WM]={"xdg_wm_base",3}, [SUBCOMPOSITOR]={"wl_subcompositor",1},
    [DATA_MANAGER]={"wl_data_device_manager",3}
};
static struct node { enum kind kind; u32 version, parent, xdg, role, buffer, next, configured, width, height; } obj[65536];
static int fd;
static u32 serial, committed;
static u32 next_serial(void) { return ++serial; }
static void create(u32 id,enum kind kind,u32 parent,u32 version) {
    CHECK(id && id<65536 && !obj[id].kind);
    obj[id]=(struct node){.kind=kind,.parent=parent,.version=version};
}
static void emit(u32 id,u32 code,const char *format,...) {
    u32 packet[1024]={id,code};
    int n=2; va_list ap; va_start(ap,format);
    while (*format) {
        char c=*format++;
        if (c=='s') {
            const char *s=va_arg(ap,const char *);
            int size=strlen(s)+1;
            packet[n++]=size;
            memcpy(packet+n,s,size);
            n+=(size+3)/4;
        } else packet[n++]=va_arg(ap,u32);
    }
    va_end(ap);
    packet[1]|=(n*4)<<16;
    struct iovec vec={packet,n*4};
    struct msghdr m={.msg_iov=&vec,.msg_iovlen=1};
    while(vec.iov_len) {
        ssize_t sent=sendmsg(fd,&m,MSG_NOSIGNAL);
        if(sent<0 && errno==EINTR) continue;
        if(sent<0 && (errno==EPIPE || errno==ECONNRESET)) return;
        CHECK(sent>0);
        vec.iov_base=(char*)vec.iov_base+sent;
        vec.iov_len-=sent;
    }
}
static void drop(u32 id) {
    obj[id]=(struct node){0};
    emit(1,1,"u",id);
}
static void callback(u32 id,u32 v) {
    emit(id,0,"u",v);
    drop(id);
}
static void bind_global(u32 *data) {
    u32 key=data[0], pos=2+(data[1]+3)/4;
    CHECK(key>=COMPOSITOR && key<=DATA_MANAGER && pos<64);
    u32 v=data[pos], id=data[pos+1];
    create(id,key,0,v);
    if(key==OUTPUT) {
        emit(id,0,"iiiiissu",0,0,510,287,0,"Test","Headless",0);
        emit(id,1,"uiii",3,1920,1080,60000);
        if(v>=2){ emit(id,3,"i",1); emit(id,2,""); }
    } else if(key==SHM) {
        emit(id,0,"u",0); emit(id,0,"u",1);
    } else if(key==SEAT) {
        emit(id,0,"u",0); if(v>=2)emit(id,1,"s","seat0");
    }
}
static void commit(u32 id) {
    struct node *w=&obj[id];
    if(w->xdg && obj[w->xdg].role && !obj[w->xdg].configured) {
        struct node *xdg=&obj[w->xdg];
        if(obj[xdg->role].kind==TOPLEVEL) emit(xdg->role,0,"iiuu",0,0,4,4);
        else emit(xdg->role,0,"iiii",0,0,xdg->width,xdg->height);
        emit(w->xdg,0,"u",next_serial());
        xdg->configured=1;
    }
    if(w->buffer) {
        if(!w->configured) {
            for(u32 i=1;i<65536;i++) if(obj[i].kind==OUTPUT) emit(id,0,"u",i);
            w->configured=1;
        }
        emit(w->buffer,0,"");
        w->buffer=0;
        committed++;
    }
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC,&ts);
    while(w->next) {
        u32 cb=w->next;
        w->next=obj[cb].next;
        callback(cb,ts.tv_sec*1000u+ts.tv_nsec/1000000);
    }
}
static void request(u32 id,u32 op,u32 *data) {
    CHECK(id<65536 && obj[id].kind);
    struct node *w=&obj[id];
    u32 a=data[0];
    switch(w->kind) {
        case DISPLAY:
            if(op==0){create(a,CALLBACK,0,1);callback(a,next_serial());}
            if(op==1){
                create(a,REGISTRY,0,1);
                for(u32 i=COMPOSITOR;i<=DATA_MANAGER;i++)
                    emit(a,0,"usu",i,globals[i].name,globals[i].version);
            }
            break;
        case REGISTRY: bind_global(data); break;
        case COMPOSITOR: create(a,op?REGION:SURFACE,id,w->version); break;
        case SHM: create(a,POOL,id,1); break;
        case POOL: if(op==0)create(a,BUFFER,id,1);else if(op==1)drop(id); break;
        case OUTPUT: if(op==0)drop(id); break;
        case SEAT: if(op==3)drop(id); break;
        case WM:
            if(op==0)drop(id);
            if(op==1)create(a,POSITIONER,id,w->version);
            if(op==2){CHECK(data[1]<65536);create(a,XDGSURFACE,data[1],w->version);obj[data[1]].xdg=a;}
            break;
        case POSITIONER:
            if(op==0)drop(id);
            if(op==1){w->width=a;w->height=data[1];}
            break;
        case POPUP:
            if(op==0)drop(id);
            if(op==2){
                CHECK(a<65536 && obj[a].kind==POSITIONER);
                struct node *xdg=&obj[w->parent];
                xdg->width=obj[a].width;xdg->height=obj[a].height;
                emit(id,2,"u",data[1]);
                emit(id,0,"iiii",0,0,xdg->width,xdg->height);
                emit(w->parent,0,"u",next_serial());
            }
            break;
        case XDGSURFACE:
            if(op==0){obj[w->parent].xdg=0;drop(id);}
            if(op==1 || op==2){create(a,op==1?TOPLEVEL:POPUP,id,w->version);w->role=a;}
            // GTK dismisses a popup if its contents cannot fit. Honour set_size.
            if(op==2){
                CHECK(data[2]<65536 && obj[data[2]].kind==POSITIONER);
                w->width=obj[data[2]].width;w->height=obj[data[2]].height;
            }
            break;
        case SURFACE:
            if(op==0)drop(id);
            if(op==1){CHECK(a<65536);w->buffer=a;}
            if(op==3){create(a,CALLBACK,id,1);obj[a].next=w->next;w->next=a;}
            if(op==6)commit(id);
            break;
        case SUBCOMPOSITOR: if(op==1)create(a,SUBSURFACE,id,1);else drop(id); break;
        case DATA_MANAGER: create(a,op?DATA_DEVICE:DATA_SOURCE,id,w->version); break;
        case DATA_SOURCE: if(op==1)drop(id);break;
        case DATA_DEVICE: if(op==2)drop(id);break;
        default: if(op==0)drop(id); break;
    }
}
static int read_messages(void) {
    static u32 buf[32769];
    static size_t length;
    struct iovec vec={(char*)buf+length,sizeof(buf)-4-length};
    char control[CMSG_SPACE(sizeof(int)*32)];
    struct msghdr m={.msg_iov=&vec,.msg_iovlen=1,.msg_control=control,.msg_controllen=sizeof(control)};
    ssize_t n=recvmsg(fd,&m,MSG_CMSG_CLOEXEC);
    if(n<0 && errno==EINTR)return 1;
    if(n<=0)return 0;
    for(struct cmsghdr *c=CMSG_FIRSTHDR(&m);c;c=CMSG_NXTHDR(&m,c)){
        if(c->cmsg_level!=SOL_SOCKET || c->cmsg_type!=SCM_RIGHTS)continue;
        int *fds=(int*)CMSG_DATA(c);
        for(size_t i=0;i<(c->cmsg_len-CMSG_LEN(0))/sizeof(int);i++)close(fds[i]);
    }
    length+=n;
    while(length>=8) {
        u32 size=buf[1]>>16;
        CHECK(size>=8 && size%4==0);
        if(length<size)break;
        request(buf[0],buf[1]&65535,buf+2);
        length-=size;
        memmove(buf,(char*)buf+size,length);
    }
    return 1;
}
int main(int argc, char **argv) {
    if (argc < 2) return 2;
    int sock[2];
    CHECK(socketpair(AF_UNIX,SOCK_STREAM|SOCK_CLOEXEC,0,sock)==0);
    pid_t parent=getpid(), child=fork();
    CHECK(child>=0);
    if (child==0) {
        CHECK(prctl(PR_SET_PDEATHSIG,SIGTERM)==0 && getppid()==parent);
        close(sock[0]);
        CHECK(fcntl(sock[1],F_SETFD,0)==0);
        char desc[32];
        snprintf(desc,sizeof desc,"%d",sock[1]);
        unsetenv("DISPLAY");
        unsetenv("WAYLAND_DISPLAY");
        unsetenv("BROADWAY_DISPLAY");
        setenv("WAYLAND_SOCKET",desc,1);
        setenv("GDK_BACKEND","wayland",1);
        setenv("GSK_RENDERER","cairo",1);
        setenv("GTK_A11Y","none",1);
        setenv("GSETTINGS_BACKEND","memory",1);
        setenv("DBUS_SESSION_BUS_ADDRESS","disabled:",1);
        setenv("DBUS_SYSTEM_BUS_ADDRESS","disabled:",1);
        execvp(argv[1],argv+1);
        perror("execvp");
        _exit(127);
    }
    close(sock[1]);
    fd=sock[0];
    create(1,DISPLAY,0,1);
    struct pollfd p={.fd=fd,.events=POLLIN};
    int status;
    for(;;) {
        pid_t ret=waitpid(child,&status,WNOHANG);
        if(ret==child) break;
        CHECK(ret>=0 || errno==EINTR);
        int ready=poll(&p,1,25);
        if(ready>0 && !read_messages()) {
            while(waitpid(child,&status,0)<0)CHECK(errno==EINTR);
            break;
        }
    }
    close(fd);
    if(getenv("OFFSCREEN_DEBUG"))fprintf(stderr,"Shm buffers committed: %u\n",committed);
    return WIFEXITED(status) ? WEXITSTATUS(status) : 128+WTERMSIG(status);
}

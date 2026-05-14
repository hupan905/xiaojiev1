#include "deepseek_api.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>

static int demo_index = 0;

static const char* demo_replies[] = {
    "Hello! I'm DeepSeek AI running in embedded mode.\nHow can I help you today?",
    "That's an interesting question! Let me think about it...\n\nBased on my analysis, here are some key points to consider.",
    "Here are a few things to consider:\n1. First, analyze the problem carefully\n2. Break it down into smaller steps\n3. Find a practical solution",
    "Great question! Based on my knowledge, the answer involves several key factors that we should explore together.",
    "I understand what you're asking. Let me explain in detail...\n\nThis is a fascinating topic with many dimensions.",
    "Thanks for asking! Here's what I know about this topic based on my training data.",
    "I'd be happy to help with that!\n\nLet me share my thoughts on this matter.",
    "That's a thoughtful question. Here's my perspective:\n\nThere are multiple ways to approach this.",
};

static char* str_dup(const char* s) {
    if (!s) return NULL;
    size_t len = strlen(s);
    char* d = (char*)malloc(len + 1);
    if (d) memcpy(d, s, len + 1);
    return d;
}

static void json_escape(char** buf, int* cap, int* len, const char* s) {
    for (; *s; s++) {
        while (*len+8 >= *cap) { *cap*=2; *buf=(char*)realloc(*buf,*cap); }
        switch(*s){
            case '"': memcpy(*buf+*len,"\\\"",2);*len+=2;break;
            case '\\':memcpy(*buf+*len,"\\\\",2);*len+=2;break;
            case '\n':memcpy(*buf+*len,"\\n",2); *len+=2;break;
            case '\r':memcpy(*buf+*len,"\\r",2); *len+=2;break;
            case '\t':memcpy(*buf+*len,"\\t",2); *len+=2;break;
            default:(*buf)[(*len)++]=*s;
        }
    }
}

static char* json_extract_str(const char* json, const char* key) {
    char search[256];
    snprintf(search, sizeof(search), "\"%s\":\"", key);
    const char* pos = strstr(json, search);
    if (!pos) return NULL;
    pos += strlen(search);
    size_t cap = 256, len = 0;
    char* out = (char*)malloc(cap);
    if (!out) return NULL;
    while (*pos && *pos != '"') {
        if (*pos == '\\' && *(pos+1)) {
            pos++;
            if (*pos=='n') { out[len++]='\n'; pos++; continue; }
            if (*pos=='t') { out[len++]='\t'; pos++; continue; }
            if (*pos=='\\'){ out[len++]='\\'; pos++; continue; }
            if (*pos=='"') { out[len++]='"';  pos++; continue; }
        }
        out[len++] = *pos++;
        if (len+2 >= cap) { cap*=2; char*t=(char*)realloc(out,cap); if(!t){free(out);return NULL;}out=t; }
    }
    out[len] = '\0';
    return out;
}

static char* build_request_body(const char* user_msg) {
    int body_cap = 2048, body_len = 0;
    char* body = (char*)malloc(body_cap);
    if (!body) return NULL;
    strcpy(body, "{\"model\":\""); body_len=(int)strlen(body);
    int ml=(int)strlen(DEEPSEEK_MODEL);
    while(body_len+ml+200>=body_cap){body_cap*=2;body=realloc(body,body_cap);}
    memcpy(body+body_len,DEEPSEEK_MODEL,ml);body_len+=ml;
    const char* t1="\",\"messages\":[{\"role\":\"system\",\"content\":\"You are a helpful assistant. Reply in English only.\"},{\"role\":\"user\",\"content\":\"";
    int t1l=(int)strlen(t1);
    while(body_len+t1l+500>=body_cap){body_cap*=2;body=realloc(body,body_cap);}
    memcpy(body+body_len,t1,t1l);body_len+=t1l;
    json_escape(&body,&body_cap,&body_len,user_msg);
    const char* t2="\"}],\"stream\":false}";
    int t2l=(int)strlen(t2);
    while(body_len+t2l+10>=body_cap){body_cap*=2;body=realloc(body,body_cap);}
    memcpy(body+body_len,t2,t2l);body_len+=t2l;
    body[body_len]='\0';
    return body;
}

#define CURL_CMD "/usr/bin/curl/curl-armv7"

// Check if file exists (use -f not -x, shell can execute it)
static int cmd_exists(const char* cmd) {
    char test[256];
    snprintf(test, sizeof(test), "test -f %s", cmd);
    return system(test) == 0;
}

// =============================================
// Strategy 1: curl (full version with HTTPS)
// =============================================
static char* try_curl(const char* body, char** err_msg) {
    // Check with both exact path and simple 'curl'
    const char* curl_path = CURL_CMD;
    if(!cmd_exists(curl_path)){
        // Fallback: try 'curl' in PATH
        if(cmd_exists("/usr/bin/curl")) curl_path = "/usr/bin/curl";
        else if(cmd_exists("/usr/local/bin/curl")) curl_path = "/usr/local/bin/curl";
        else{
            printf("[AI] curl not found at: %s /usr/bin/curl /usr/local/bin/curl\n", CURL_CMD);
            if(err_msg)*err_msg=str_dup("curl not installed");
            return NULL;
        }
    }
    printf("[AI] Using curl at: %s\n", curl_path);

    const char* tmp_path = "/tmp/ds_req.json";
    FILE* tf = fopen(tmp_path, "w");
    if(!tf){tmp_path="./ds_req.json";tf=fopen(tmp_path,"w");}
    if(!tf)return NULL;
    fputs(body,tf);fclose(tf);

    // Try multiple curl formats for compatibility
    const char* cmds[] = {
        // Format A: standard curl with --insecure
        "%s -s --max-time 10 --insecure "
        "-H 'Content-Type: application/json' "
        "-H 'Authorization: Bearer %s' "
        "-d @%s '%s' 2>&1",

        // Format B: no --insecure flag
        "%s -s --max-time 10 "
        "-H 'Content-Type: application/json' "
        "-H 'Authorization: Bearer %s' "
        "-d @%s '%s' 2>&1",

        // Format C: short options
        "%s -sk -m 10 "
        "-H 'Content-Type: application/json' "
        "-H 'Authorization: Bearer %s' "
        "-d @%s '%s' 2>&1",
        NULL
    };

    for(int i=0;cmds[i];i++){
        char cmd[2048];
        snprintf(cmd,sizeof(cmd),cmds[i],curl_path,DEEPSEEK_API_KEY,tmp_path,DEEPSEEK_API_URL);

        printf("[AI] curl[%d] cmd: %.200s\n", i, cmd);

        FILE* p=popen(cmd,"r");
        if(!p){
            printf("[AI] curl[%d] popen failed\n", i);
            continue;
        }

        char resp[65536];
        size_t total=fread(resp,1,sizeof(resp)-1,p);
        resp[total]='\0';
        int status=pclose(p);

        printf("[AI] curl[%d] status=%d bytes=%d\n", i, status, (int)total);

        if(total>0 && status==0){
            unlink(tmp_path);
            return str_dup(resp);
        }
        // Show first 100 chars of response for debugging
        if(total > 0){
            printf("[AI] curl[%d] non-zero status, resp=%.100s\n", i, resp);
        }
    }

    unlink(tmp_path);
    if(err_msg)*err_msg=str_dup("curl request failed");
    return NULL;
}

// =============================================
// Strategy 2: wget (full or busybox version)
// =============================================
static char* try_wget(const char* body, char** err_msg) {
    // Check both wget and busybox wget
    int has_wget = cmd_exists("wget");
    int has_busybox_wget = 0;
    if(!has_wget){
        char test[128];
        snprintf(test,sizeof(test),"busybox wget --help >/dev/null 2>&1");
        has_busybox_wget=(system(test)==0);
    }
    if(!has_wget&&!has_busybox_wget){
        if(err_msg)*err_msg=str_dup("wget not installed");
        return NULL;
    }

    const char* tmp_path="/tmp/ds_req.json";
    FILE* tf=fopen(tmp_path,"w");
    if(!tf){tmp_path="./ds_req.json";tf=fopen(tmp_path,"w");}
    if(!tf)return NULL;
    fputs(body,tf);fclose(tf);

    const char* wget_cmd = has_busybox_wget&&!has_wget ? "busybox wget" : "wget";

    // Try multiple wget formats
    const char* cmds[] = {
        // Format A: GNU wget with headers
        "%s -q -O- --timeout=10 --no-check-certificate "
        "--header='Content-Type: application/json' "
        "--header='Authorization: Bearer %s' "
        "--post-file=%s '%s' 2>/dev/null",

        // Format B: simpler post-data
        "%s -q -O- --timeout=10 --no-check-certificate "
        "--post-file=%s "
        "--header='Content-Type: application/json' "
        "--header='Authorization: Bearer %s' "
        "'%s' 2>/dev/null",

        // Format C: busybox-compatible (minimal options)
        "%s -q -O- --timeout=10 "
        "--post-file='%s' '%s' 2>/dev/null",

        // Format D: pipe method for busybox
        "cat %s | %s -q -O- --timeout=10 "
        "--header='Content-Type: application/json' "
        "--header='Authorization: Bearer %s' "
        "--post-data=@- '%s' 2>/dev/null",
        NULL
    };

    for(int i=0;cmds[i];i++){
        char cmd[1024];
        snprintf(cmd,sizeof(cmd),cmds[i],wget_cmd,DEEPSEEK_API_KEY,tmp_path,DEEPSEEK_API_URL,
                 tmp_path,DEEPSEEK_API_KEY,DEEPSEEK_API_URL);

        FILE* p=popen(cmd,"r");
        if(!p)continue;

        char resp[65536];
        size_t total=fread(resp,1,sizeof(resp)-1,p);
        resp[total]='\0';
        int status=pclose(p);

        if(total>0 && status==0){
            // Verify it's JSON not HTML
            if(strncmp(resp,"{",1)==0 || strncmp(resp,"[",1)==0){
                unlink(tmp_path);
                printf("[AI] wget[%d] OK got JSON (%d bytes)\n",i,(int)total);
                return str_dup(resp);
            }
            printf("[AI] wget[%d] got non-JSON (%.80s)\n",i,resp);
        }else{
            printf("[AI] wget[%d] failed status=%d bytes=%d\n",i,status,(int)total);
        }
    }

    unlink(tmp_path);
    if(err_msg)*err_msg=str_dup("wget request failed");
    return NULL;
}

// =============================================
// Strategy 3: Raw TCP to port 80 (HTTP only - won't work for DeepSeek)
// But we try anyway as last resort
// =============================================
static char* try_raw_http(const char* body, char** err_msg) {
    // Use HTTP endpoint on port 80 - some APIs redirect
    char url_copy[256];
    strncpy(url_copy,DEEPSEEK_API_URL,sizeof(url_copy)-1);
    char* host_start=strstr(url_copy,"://");
    if(!host_start){if(err_msg)*err_msg=str_dup("Bad URL");return NULL;}
    host_start+=3;
    char* slash=strchr(host_start,'/');
    char host[128];
    int port=80;

    if(slash){
        int hlen=(int)(slash-host_start);
        strncpy(host,host_start,hlen);host[hlen]='\0';
    }else{
        strcpy(host,host_start);slash="/";
    }

    struct timeval tv={5,0};
    int sock=socket(AF_INET,SOCK_STREAM,0);
    if(sock<0)return NULL;
    setsockopt(sock,SOL_SOCKET,SO_SNDTIMEO,&tv,sizeof(tv));
    setsockopt(sock,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof(tv));

    struct hostent*he=gethostbyname(host);
    if(!he){close(sock);if(err_msg)*err_msg=str_dup("DNS failed");return NULL;}

    struct sockaddr_in addr;
    memset(&addr,0,sizeof(addr));
    addr.sin_family=AF_INET;
    addr.sin_port=htons(port);
    memcpy(&addr.sin_addr.s_addr,he->h_addr_list[0],he->h_length);

    if(connect(sock,(struct sockaddr*)&addr,sizeof(addr))<0){
        close(sock);if(err_msg)*err_msg=str_dup("Connect failed");return NULL;
    }

    int blen=(int)strlen(body);
    char req[4096];
    int rlen=snprintf(req,sizeof(req),
        "POST %s HTTP/1.1\r\nHost: %s\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: %d\r\n"
        "Connection: close\r\n\r\n%s",
        slash?slash:"/",host,blen,body);

    send(sock,req,rlen,0);

    char resp[65536]={0};
    int total=0,n;
    while((n=recv(sock,resp+total,sizeof(resp)-total-1,0))>0){
        total+=n;if(total>=(int)sizeof(resp)-1)break;
    }
    close(sock);

    // Skip headers
    char* body_start=strstr(resp,"\r\n\r\n");
    if(body_start){
        memmove(resp,body_start+4,strlen(body_start+4)+1);
    }

    if(total<=0||resp[0]=='\0'){
        if(err_msg)*err_msg=str_dup("No response");
        return NULL;
    }

    // Check if we got actual JSON (port 80 sometimes works!)
    if(strncmp(resp,"{",1)==0){
        printf("[AI] raw HTTP got JSON! (%d bytes)\n",(int)strlen(resp));
        return str_dup(resp);
    }

    printf("[AI] raw HTTP got: %.100s\n",resp);
    if(err_msg)*err_msg=str_dup("Server rejected plain HTTP");
    return NULL;
}

// =============================================
// Main entry point
// =============================================
void deepseek_init(void) {
    printf("[AI] ======== DEEPSEEK AI INIT =======\n");
    printf("[AI] Checking available tools...\n");

    if(cmd_exists(CURL_CMD)) printf("[AI]   [OK] " CURL_CMD "\n");
    else printf("[AI]   [MISSING] " CURL_CMD "\n");

    if(cmd_exists("wget")) printf("[AI]   [OK] wget available\n");
    else if(system("busybox wget --help >/dev/null 2>&1")==0)
        printf("[AI]   [OK] busybox wget available\n");
    else printf("[AI]   [MISSING] wget\n");

    printf("[AI] API: %s\n",DEEPSEEK_API_URL);
    printf("[AI] Model: %s\n",DEEPSEEK_MODEL);
    printf("[AI] =====================================\n");
}

char* deepseek_send_message(const char* user_msg) {
    if(!user_msg||!user_msg[0]) return str_dup("Please enter a question.");

    printf("\n[AI] >>> Question: %.100s\n",user_msg);

    if(strcmp(DEEPSEEK_API_KEY,"your-api-key-here")==0){
        printf("[AI] No API key -> DEMO mode\n");
        const char*r=demo_replies[demo_index++%8];
        return str_dup(r);
    }

    char* body=build_request_body(user_msg);
    if(!body)return str_dup("Memory error");

    char* resp=NULL,*err=NULL;

    // Strategy 1: curl
    resp=try_curl(body,&err);
    if(resp){free(body);goto PARSE;}
    printf("[AI] curl: %s\n",err?err:"failed");if(err)free(err);err=NULL;

    // Strategy 2: wget
    resp=try_wget(body,&err);
    if(resp){free(body);goto PARSE;}
    printf("[AI] wget: %s\n",err?err:"failed");if(err)free(err);err=NULL;

    // Strategy 3: raw HTTP
    resp=try_raw_http(body,&err);
    if(resp){free(body);goto PARSE;}
    printf("[AI] raw HTTP: %s\n",err?err:"failed");if(err)free(err);err=NULL;

    free(body);
    printf("[AI] === ALL STRATEGIES FAILED -> DEMO ===\n");
    {
        const char* r = demo_replies[demo_index++ % 8];
        return str_dup(r);
    }

PARSE:
    ;
    // Parse JSON response
    char* content=json_extract_str(resp,"content");
    if(content&&strlen(content)>0){
        printf("[AI] <<< Real AI reply received!\n");
        free(resp);
        return content;
    }
    free(content);

    char* api_err=json_extract_str(resp,"message");
    if(api_err&&strlen(api_err)>0){
        char r[1024];
        snprintf(r,sizeof(r),"[API Error] %s",api_err);
        free(api_err);free(resp);
        printf("[AI] <<< API error: %s\n",r);
        return str_dup(r);
    }
    free(api_err);

    printf("[AI] <<< Raw response: %.200s\n",resp);
    return resp;
}

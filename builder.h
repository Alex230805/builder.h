#ifndef BUILDER_H
#define BUILDER_H


#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h>
#include <pthread.h>
#include <string.h>
#include <dirent.h>
#include <assert.h>
#include <stdnoreturn.h>
#include <time.h>
#include <sys/time.h>


#define DEFAULT_ALLOCATOR_BUFFER_LENGTH 1024*128
#define STATIC_BUFFER_LENGTH 1024*4
#define COPY_BUFFER_SIZE 1024
#define DEFAULT_SEARCH_PATH_SIZE 512
#define DEFAULT_SB_SIZE 64


#define DEFAULT_FOLDER_SIZE	32
#define DEFAULT_CMD_LIST_SIZE 16
#define DEFAULT_CMD_SIZE 16
#define DEFAULT_PATH_SIZE 32


/* dummy process return status, any new spawned process
   will have this as placeholder for the expected value.
   Change it if needed.
*/

#ifndef INIT_P_RETURN
#   define INIT_P_RETURN 133769
#endif


/* size macro */

#define CMD_SIZE (sizeof(Cmd))
#define CMD_LIST_SIZE (sizeof(Cmd_List))
#define PROCESS_SIZE (sizeof(Process))
#define PROCESS_VIEW (sizeof(Process_View))
#define PATH_SIZE (sizeof(Path))
#define FOLDER_SIZE (sizeof(Folder))
/* #define STRING_BUILDER_SIZE (sizeof(String_Builder)) */
#define ALLOCATOR_SIZE (sizeof(Allocator))


#ifndef HASH_PREFIX
#   define HASH_PREFIX "."
#endif

#ifndef HASH_FILE
#   define HASH_FILE HASH_PREFIX"builder_hash"
#endif


#define cmd_set(cmd, ...)\
		cmd_set_imp((&cmd), (char* []){__VA_ARGS__, NULL})

#define shell_run(...)\
	shell_run_imp((char*[]){__VA_ARGS__, NULL})

#ifdef __APPLE__
#   define MACOS true
#else 
#   define MACOS false
#endif

#ifdef __linux
#   define LINUX true
#else 
#   define LINUX false
#endif

#define WIN32 false // not supported yet

#ifndef ENABLE_ALLOCATOR_LOG
#   define ENABLE_ALLOCATOR_LOG false
#endif

#define ARRAY_SIZE(buffer) (*((int*)(buffer-sizeof(uintptr_t))))
#define ARG_IS(w) ((strcmp(argv[(i)], (w)) == 0) ? true : false )


#ifndef QUIET_LOGS

#define PRINT(prefix, content, ...) fprintf(stdout, "["prefix"] "content"\n", __VA_ARGS__)
#define ERROR(prefix, content, ...) fprintf(stdout, "[ERROR: "prefix"] "content"\n", __VA_ARGS__)
#define TODO(content) fprintf(stdout, "[TODO] "content"\n")

#else

#define PRINT(prefix, content, ...) (void)0
#define ERROR(prefix, content, ...) (void)0
#define TODO(content) (void)0

#endif

#ifndef BUILDER_NO_WARNING
#   define WARNING(content, ...) fprintf(stdout, "[WARNING] "content"\n", __VA_ARGS__)
#else
#   define WARNING(content, ...) (void)0
#endif

#define UNIMPLEMENTED(func_name)							\
	do{														\
		fprintf(stdout, "[NOT IMPLEMENTED] "func_name"\n"); \
		exit(1);											\
	}while(0)


#define UNUSED(var_name)\
	(void)var_name

#define sync_run(cmd)						\
	do{										\
		wait_on_process(spawn_process(&(cmd)));\
	}while(0)								\


#define async_run(cmd)			\
	do{							\
		spawn_process(&(cmd));	\
	}while(0)					\



#ifdef BUILDER_SCRIPT

#define BUILDER_IMP

#define main()                                                          \
	main(int argc, char** argv){                                        \
        srand(time(NULL));                                              \
      entry:                                                            \
		init_alloc();                                                   \
		builder_main_auto_rebuild(NULL);                                \
        int d = builder_main(argc, argv);                               \
        switch(d){                                                      \
        case FORCE_REBUILD_CHECK:                                       \
            PRINT("BUILDER", "Forcing autorebuild check, error code %d", d); \
			write_file(HASH_FILE, "0");                                 \
			builder_main_auto_rebuild(NULL);                            \
            break;                                                      \
        case RESET_ALLOCATOR:                                           \
            PRINT("ALLOCATOR", "Allocator reset message triggered\n");  \
            close_alloc();                                              \
            memset(allocator, 0, ALLOCATOR_SIZE);                       \
            goto entry;                                                 \
            break;                                                      \
        default:                                                        \
            PRINT("UNKNOWN ERROR", "Execution returned with error code %d", d); \
            break;                                                      \
        }                                                               \
		close_alloc();                                                  \
    }                                                                   \
	int builder_main(int argc , char** argv)

#endif

typedef enum: int{
    FORCE_REBUILD_CHECK,
    RESET_ALLOCATOR
}Return_Status;

typedef struct{
	char** array;
	size_t tracker;
	size_t size;
}Cmd;

typedef struct{
	Cmd** array;
	size_t tracker;
	size_t size;
}Cmd_List;

typedef struct{
	pid_t pid;
	int  ret_status;
    suseconds_t time;
}Process;

typedef struct{
	Process** array;
	size_t size;
}Process_View;


typedef struct{
	char** tree;
	size_t depth;
	size_t size;
	char*  raw_path;
	bool not_abs;
}Path;

typedef struct{
	char** contents_name; 
	size_t tracker;
	size_t size;
}Folder;


typedef enum: unsigned char{
    V = 1,                          /* vowel */
    C,                          /* consonant */
    END
}C_Type;


/* typedef struct{ */
/* 	char* str; */
/* 	size_t tracker; */
/* 	size_t size; */
/* }String_Builder; */


/* Allocator flags for pages */

#define ALLOCATED 1
#define FREE 0
#define PERMANENT 2

typedef struct{
	bool enabled;			// enable status for the allocator
	char* memory;			// main memory pool tracker;
	size_t memory_tracker;

	void** memory_journal;  // memory pointers journal
	int* memory_status;		// memory status indicator, mapped to tjournal
	int* memory_size;		// memory status indicator, mapped to tjournal
	int memory_journal_tracker;

	char static_memory[STATIC_BUFFER_LENGTH];   // static memory pool. Dedicated to threads
	size_t static_memory_tracker;
}Allocator;


static char global_search_path[DEFAULT_SEARCH_PATH_SIZE] = {0};

extern Allocator allocator;


#define auto_rebuild(src, out, ...)                                     \
	do{                                                                 \
        auto_rebuild_imp((src), (out), argc, argv, (char* []){__VA_ARGS__, NULL}); \
	}while(0)


#ifndef STRIP_DEFAULT_AUTOREBUILD
#define builder_main_auto_rebuild(...)                                  \
	do{                                                                 \
		char buffer[256] = {0};                                         \
		strcpy(buffer, argv[0]);                                        \
		strcat(buffer, ".c");                                           \
		auto_rebuild_imp(buffer, argv[0], argc, argv, (char* []){__VA_ARGS__, NULL}); \
	}while(0)
#else 
#define builder_main_auto_rebuild(...) (void)0
#endif




void auto_rebuild_imp(char* src_name, char* output_name, int argc, char** argv, char** flags);

int builder_main(int argc, char** argv);

void init_alloc();
void close_alloc();

void* local_alloc(int size);
void local_free(void* ptr);
void* static_alloc(int size);
void* freeze_ptr(void *ptr);
void* release_ptr(void* ptr);
char* local_strdup(char* str);

char* get_current_path();
void set_search_path(char* search_path);
bool search_valid_path(char* bin);
void print_search_path();

Path* path_chop(char* path);
void path_destroy(Path* p);
void path_render_raw(Path* p);
void path_append(Path* p, char* dir);
void path_set_mode(Path* p, bool p_type);

void cmd_set_imp(Cmd* cmd, char* list[]);
void cmd_append(Cmd* cmd, char* string);
void cmd_list_append(Cmd_List* list, Cmd* cmd);
void cmd_destroy(Cmd* cmd);
void cmd_list_destroy(Cmd_List* cmd_list);
pid_t cmd_execute(Cmd* cmd);
pid_t* cmd_execute_list(Cmd_List* cmd);
static void capture_return(Process* process);
Process* spawn_process(Cmd* cmd);
Process_View* spawn_process_list(Cmd_List* cmd);
void wait_on_process(Process* proc);
void wait_on_process_list(Process_View* procs);

char* get_sha512(char* string);
char* get_sha256(char* string);
char* get_sha1(char* string);

char* get_sha512_from_file(char* file);
char* get_sha256_from_file(char* file);
char* get_sha1_from_file(char* file);

char* read_file(char* file);
void  write_file(char* file, char* content);
bool  folder_exist(char* path);
bool  file_exist(char* path);
bool file_has_changed(char* filename);

void make_folder_if_not_exist(char* path);
char* shell_get_stdout(char* cmd, size_t size);
int shell_run_command(char* cmd);
int shell_run_imp(char* cmd[]);

Folder* grep_from_dir(char* path, char* needle);
void folder_destroy(Folder* folder);
Folder* get_dir_content(char* path);
bool is_file_present(char* path, char* name);

/* String_Builder* sb_init(char* content); */
/* void sb_concat(String_Builder* sb, char* str); */
/* void sb_insert(String_Builder* sb, char* str, size_t index); */
/* void sb_destroy(String_Builder *sb);  */

#define gen_word(...)\
    gen_word_imp(((C_Type []){__VA_ARGS__, END}))

bool is_vow(char c);
char gen_vow();
char gen_cons();
char gen_char();
char* gen_word_imp(C_Type type[]);


#ifdef BUILDER_IMP

Allocator allocator = {0};

void auto_rebuild_imp(char* src_name, char* output_name, int argc, char** argv, char** flags){
	if(access(HASH_FILE, F_OK) != 0){
		char* sha = get_sha256_from_file(src_name);
		write_file(HASH_FILE, sha);
		local_free(sha);
		return;
	}
	char* current = get_sha256_from_file(src_name);
	char* old	  = read_file(HASH_FILE);
	if(strcmp(old, current) != 0){
		PRINT("AUTOREBUILD", "Difference found inside '%s', rebuilding..", src_name);
		Cmd cmd = {0};

		cmd_set(cmd, "gcc", src_name, "-o", output_name);
        int i=0;
        while(flags != NULL && flags[i] != NULL){
            cmd_append(&cmd, flags[i]);
            i+=1;
        }
		wait_on_process(spawn_process(&cmd));
		char* sha = get_sha256_from_file(src_name);
		write_file(HASH_FILE, sha);
        set_search_path(get_current_path());

		if(allocator.enabled) cmd_destroy(&cmd);
		cmd.tracker = 0;
		for(int i=0; i < argc; i++){
			cmd_append(&cmd, argv[i]);
		}
		wait_on_process(spawn_process(&cmd));
		exit(0);
	}
	local_free(current);
    current = NULL;
	local_free(old);
    old = NULL;
	return;
}


void init_alloc(){
	memset(&allocator, 0, sizeof(Allocator));
	allocator.memory = (char*)malloc(sizeof(char)*DEFAULT_ALLOCATOR_BUFFER_LENGTH);
	allocator.memory_journal = (void**)malloc(sizeof(void*)*DEFAULT_ALLOCATOR_BUFFER_LENGTH);
	allocator.memory_status = (int*)malloc(sizeof(int)*DEFAULT_ALLOCATOR_BUFFER_LENGTH);
	allocator.memory_size = (int*)malloc(sizeof(int)*DEFAULT_ALLOCATOR_BUFFER_LENGTH);
	allocator.enabled = true;
	return;
}


void close_alloc(){
	allocator.enabled = false;
	free(allocator.memory); allocator.memory = NULL;
	free(allocator.memory_journal); allocator.memory_journal = NULL;
	free(allocator.memory_status); allocator.memory_status = NULL;
	free(allocator.memory_size); allocator.memory_size = NULL;
}

void* local_alloc(int size){
	void* ptr = NULL;
	if(!allocator.enabled){
		ptr = malloc(sizeof(char)*size + sizeof(uintptr_t));
		assert(ptr != NULL);
		ptr += sizeof(uintptr_t);
		ARRAY_SIZE(ptr) = size;
		return ptr;
	
	}
    assert(size+sizeof(uintptr_t) < DEFAULT_ALLOCATOR_BUFFER_LENGTH);
	int position = allocator.memory_journal_tracker;

	for(int i=0;i<allocator.memory_journal_tracker; i++){
		if(allocator.memory_status[i] == FREE && allocator.memory_size[i] <= (int)(size+sizeof(uintptr_t))){
			ptr = allocator.memory_journal[i];
			if(ENABLE_ALLOCATOR_LOG) PRINT("local_alloc", "valid memory match usable", NULL);
			position = i;
			break;
		}
	}
	if(ptr == NULL){
		if(ENABLE_ALLOCATOR_LOG) PRINT("local_alloc", "grep new pointer from pool", NULL);
		bool data_hit = true;
		while(data_hit){
			data_hit = false;
			ptr = &allocator.memory[allocator.memory_tracker];
			int i;
			for(i=0;i<allocator.memory_journal_tracker; i++){
				if(allocator.memory_journal[i] == ptr && allocator.memory_status[i] == PERMANENT){
					data_hit = true;
					if(ENABLE_ALLOCATOR_LOG) PRINT("local_alloc", "data hit with another pointer which is flagged as freezed, searching for new pointer", NULL);
					break;
				}
			}
			if(data_hit){
				allocator.memory_tracker += allocator.memory_size[i];
			}
		}
		allocator.memory_tracker += size+sizeof(uintptr_t);
		allocator.memory_journal[position] = ptr;
		allocator.memory_journal_tracker += 1;
	}

	allocator.memory_status[position] = ALLOCATED;
	allocator.memory_size[position] = size+sizeof(uintptr_t);
	
	if(allocator.memory_tracker >= DEFAULT_ALLOCATOR_BUFFER_LENGTH) allocator.memory_tracker = 0;
	if(allocator.memory_journal_tracker >= DEFAULT_ALLOCATOR_BUFFER_LENGTH) allocator.memory_journal_tracker = 0;

	assert(ptr != NULL);
	if(ENABLE_ALLOCATOR_LOG) PRINT("local_alloc", "Allocating %p", ptr);
	memset(ptr, 0, size+sizeof(uintptr_t));
	ptr += sizeof(uintptr_t);
	ARRAY_SIZE(ptr) = size;
	return ptr;
}


void local_free(void* ptr){
	if(!allocator.enabled) {
        WARNING("local_free: beware that only pointers allocated with local_alloc can be freed with local_free", NULL);
        if(ptr != NULL){
            ptr -= sizeof(uintptr_t);
            free(ptr);
            ptr = NULL;
        }
        return;
    }
	if(ENABLE_ALLOCATOR_LOG){
		PRINT("local_free", "free ptr %p", ptr);
	}
    if(ptr == NULL) return;
	for(int i=0;i<allocator.memory_journal_tracker; i++){
		if(ptr-sizeof(uintptr_t) == allocator.memory_journal[allocator.memory_journal_tracker] && allocator.memory_status[i] == ALLOCATED){
			if(ENABLE_ALLOCATOR_LOG) PRINT("local_free", "pointer match found, flag it to free now", NULL);
			allocator.memory_status[i] = FREE;
			break;
		}
	}
	return;
}

void* freeze_ptr(void *ptr){
	if(!allocator.enabled) {
        /* WARNING("freeze_ptr", "cannot freeze a pointer not allocated with local_alloc. Also, the allocator must be enabled", NULL); */
        return ptr;
    }
	for(int i=0;i<allocator.memory_journal_tracker; i++){
		if(allocator.memory_journal[i] == ptr-sizeof(uintptr_t) && allocator.memory_status[i] == ALLOCATED){
			if(ENABLE_ALLOCATOR_LOG) PRINT("freeze_ptr", "allocated pointer %p is now freezed", ptr);
			allocator.memory_status[i] = PERMANENT;
			break;
		}
	}
	return ptr;
}

void* release_ptr(void* ptr){
	if(!allocator.enabled) {
        /* WARNING("release_ptr", "cannot release a pointer not allocated with local_alloc. Also, the allocator must be enabled", NULL); */
        return ptr;
    }
	for(int i=0;i<allocator.memory_journal_tracker; i++){
		if(allocator.memory_journal[i] == ptr-sizeof(uintptr_t) && allocator.memory_status[i] == PERMANENT){
			if(ENABLE_ALLOCATOR_LOG) PRINT("release_ptr", "allocated pointer %p is now released, it can be deallocated now", ptr);
			allocator.memory_status[i] = ALLOCATED;
			break;
		}
	}
	return ptr;
}

char* local_strdup(char* str){
	if(str == NULL) return NULL;
	char* dest = (char*)local_alloc(sizeof(char)*strlen(str)+1);
	strcpy(dest, str);
	dest[strlen(str)] = '\0';
	return dest;
}

void* static_alloc(int size){
	assert(size < STATIC_BUFFER_LENGTH);
	void* ptr = &allocator.static_memory[allocator.static_memory_tracker];
	allocator.static_memory_tracker += size+sizeof(uintptr_t);
	if(allocator.static_memory_tracker >= STATIC_BUFFER_LENGTH) allocator.static_memory_tracker=0;
	memset(ptr, 0, size+sizeof(uintptr_t));
	ptr += sizeof(uintptr_t);
	return ptr;
}

char* get_current_path(){
	size_t size = COPY_BUFFER_SIZE;
	FILE* fp = popen("echo $PWD", "r");
	char* p = (char*)local_alloc(sizeof(char)*size+1);
	fread(p, sizeof(char), size, fp);
	p[size] = '\0';
	char* nl = strchr(p, '\n');
	if(nl != NULL) *nl = '\0';
	pclose(fp);
	return p;
}


void set_search_path(char* search_path){
	if(search_path == NULL){
		search_path[0] = '\0';
		return;
	}
	strcpy(global_search_path, search_path);
}


bool search_valid_path(char* bin){
	char* buffer = NULL;
	size_t size = 4096;
	FILE* fp = popen("echo $PATH", "r");
	buffer = (char*)local_alloc((sizeof(char)*size)+1);
	fread(buffer, sizeof(char), size, fp);
	buffer[size] = '\0';
	if(strchr(buffer, '\n')) *(strchr(buffer, '\n')) = '\0';
	
	char* c = strchr(buffer, ':');
	char* pos = (char*)local_alloc(sizeof(char)*DEFAULT_SEARCH_PATH_SIZE);

	bool end = false;
	while(!end){
		int size = c - buffer;
		memcpy(pos, buffer, size);
		pos[size] = '\0';
		strcat(pos, "/");
		strcat(pos, bin);
		if(!access(pos, F_OK)){
			memcpy(global_search_path, buffer, size);
			global_search_path[size] = '\0';
			end = true;
		}
		if(*c == '\0') break;
		buffer = c+1;
		c = strchr(buffer, ':');
		if(c == NULL){
			c = strchr(buffer, '\0');
		}
	}
    if(allocator.enabled){
        local_free(pos);
        local_free(buffer);
    }
	pclose(fp);
	return end;
}

void print_search_path(){
	PRINT("BUILDER Global Search Path", "'%s'", global_search_path);
}

void path_render_raw(Path* p){
	size_t render_size = 0;
	for(size_t i=0;i<p->depth; i++){
		render_size += strlen(p->tree[i]);
	}
	render_size*=2;
	p->raw_path = (char*)freeze_ptr(local_alloc(sizeof(char)*render_size+1));
	memset(p->raw_path, 0x00, render_size);
	if(!p->not_abs){
		strcat(p->raw_path, "/");
	}
	for(size_t i=0;i<p->depth; i++){
		strcat(p->raw_path, p->tree[i]);
		if(i+1 < p->depth){
			strcat(p->raw_path, "/");
		}
	}
	return;
}

Path* path_chop(char* path){
	char* n = NULL;
	size_t i=0;
	char* cache = path;
	do{ n = strchr(cache, '/'); i+=1; cache  = n+1; }while(n != NULL);
	cache = path;
	Path* p = (Path*)freeze_ptr(local_alloc(sizeof(Path)));
	p->depth = i;
	p->size = (i*2 > DEFAULT_SEARCH_PATH_SIZE) ? i*2 : DEFAULT_SEARCH_PATH_SIZE;
	p->tree = (char**)freeze_ptr(local_alloc(sizeof(char*)*p->size+1));
	p->raw_path = NULL;
	bool end = false;
	size_t tracker = 0;
	for(size_t i = 0;i<p->depth && !end; i++){
		n = strchr(cache, '/');
		if(n == NULL) {
			n = strchr(cache, '\0');
			end = true;
		}
		int len = n - cache;
		if(len > 0){
			p->tree[tracker] = (char*)freeze_ptr(local_alloc(sizeof(char)*len+1));
			memcpy(p->tree[tracker], cache, sizeof(char)*len);
			p->tree[tracker][len] = '\0';
			tracker += 1;
		}
		cache = n+1;
	}
	p->depth = tracker;
	path_render_raw(p);
	return p;
}

void path_destroy(Path* p){
	if(!allocator.enabled) {
        WARNING("path_destroy: Allocator not initialized, you must handle the deallocation by yourself!", NULL);
        return;
    }
	for(size_t i=0;i<p->size; i++){
		if(p->tree[i] != NULL){
			local_free(release_ptr(p->tree[i]));
		}
	}
	local_free(release_ptr(p->raw_path));
	local_free(release_ptr(p->tree));
	//local_free(release_ptr(p));
	p->tree = NULL;
	p->raw_path = NULL;
	p->depth = 0;
}



void path_append(Path* p, char* dir){
	assert(p != NULL);
	if(p->tree == NULL || p->size < DEFAULT_PATH_SIZE){
		p->depth = 0;
		p->size = DEFAULT_PATH_SIZE;
		p->tree = (char**)freeze_ptr(local_alloc(sizeof(char*)*p->size));
		p->raw_path = NULL;
	}
	if(p->depth+1 >= p->size){
		char** old = p->tree;
		if(p->size == 0){
			p->size = DEFAULT_PATH_SIZE;	
		}else{
			p->size *= 2;
		}
		p->tree = (char**)freeze_ptr(local_alloc(sizeof(char*)*p->size));
		for(size_t i=0;i<p->depth; i++){
			p->tree[i] = old[i];
		}
		local_free(release_ptr(old));
	}
	p->tree[p->depth] = local_strdup(dir);
	p->depth += 1;
	local_free(release_ptr(p->raw_path));
	p->raw_path = NULL;
	path_render_raw(p);
	return;
}

void path_set_mode(Path* p, bool p_type){
	p->not_abs = p_type;
}


void cmd_set_imp(Cmd* cmd, char* list[]){
	if(cmd->tracker > 0) cmd_destroy(cmd);
	cmd->tracker = 0;
	int i=0;
	while(list[i] != NULL){
		cmd_append(cmd, list[i]);
		i+=1;
	}
}

void cmd_append(Cmd* cmd, char* string){
	assert(cmd != NULL);
	if(cmd->array == NULL || cmd->size < DEFAULT_CMD_SIZE){
		cmd->array = (char**)freeze_ptr(local_alloc(sizeof(char*)*DEFAULT_CMD_SIZE));
		cmd->size = DEFAULT_CMD_SIZE;
		cmd->tracker = 0;
	}
	cmd->array[cmd->tracker] = freeze_ptr(local_strdup(string));
	cmd->tracker += 1;
	if(cmd->tracker >= cmd->size){
		char** old = cmd->array;
		cmd->array = (char**)freeze_ptr(local_alloc(sizeof(char*)*cmd->size*2));
		cmd->size *= 2;
		for(size_t i=0;i<cmd->tracker; i++){
			cmd->array[i] = old[i];
		}
		local_free(release_ptr(old));
	}
}

void cmd_list_append(Cmd_List* list, Cmd* cmd){
	if(list->size == 0){
		list->array = (Cmd**)freeze_ptr(local_alloc(sizeof(Cmd*)*DEFAULT_CMD_LIST_SIZE));
		list->size = DEFAULT_CMD_LIST_SIZE;
		list->tracker = 0;
	}
	list->array[list->tracker] = cmd;
	list->tracker += 1;
	if(list->tracker >= list->size){
		Cmd** old_array = list->array;
		list->array = (Cmd**)freeze_ptr(local_alloc(sizeof(Cmd*)*list->size*2));
		list->size *= 2;
		for(size_t i=0;i<list->tracker; i++){
			list->array[i] = old_array[i];
		}
		local_free(release_ptr(old_array));
	}
}


void cmd_destroy(Cmd* cmd){
	if(!allocator.enabled) {
        WARNING("cmd_destroy: Allocator not initialized, you must handle the deallocation by yourself!", NULL);
        return;
    }
	for(size_t i=0;i<cmd->size; i++){
		if(cmd->array[i] != NULL){
			local_free(release_ptr(cmd->array[i]));
		}
	}
	local_free(release_ptr(cmd->array));
	cmd->array = NULL;
	cmd->tracker = 0;
	cmd->size = 0;
}

void cmd_list_destroy(Cmd_List* cmd_list){
	if(!allocator.enabled) {
        WARNING("cmd_list_destroy: Allocator not initialized, you must handle the deallocation by yourself!", NULL);
        return;
    }
	for(size_t i=0;i<cmd_list->size; i++){
		if(cmd_list->array[i] != NULL){
			cmd_destroy(cmd_list->array[i]);
		}
	}
	local_free(release_ptr(cmd_list->array));
	cmd_list->array = NULL;
	cmd_list->tracker = 0;
	cmd_list->size = 0;
}

pid_t cmd_execute(Cmd* cmd){
	Path* exp = path_chop(global_search_path);
	path_append(exp, cmd->array[0]);
	char* ex = exp->raw_path;
	if(access(ex, F_OK) != 0){
		PRINT("WARNING", "Path not provided for '%s', searching from system's default", cmd->array[0]);
		if(!search_valid_path(cmd->array[0])){
			ERROR("EXECUTABLE LOCATION", "Unable to locate executable '%s', please provide the search path using 'set_search_path' and 'get_current_path' for executable in the current location", cmd->array[0]);
			return 0;
		}

		path_destroy(exp);
		exp = path_chop(global_search_path);
		path_append(exp, cmd->array[0]);
		ex = exp->raw_path;
	}
#ifndef QUIET_LOGS
	printf("[CMD] -> [ ");
	for(size_t i=0;i<cmd->tracker; i++){
		if(i==0){
			printf("%s", ex);
		}else{
			printf("%s", cmd->array[i]);
		}
		if(i+1 < cmd->tracker){
			printf(", ");
		}
	}
	printf(" ]\n");
#endif
	cmd_append(cmd, NULL);
	fflush(NULL);
	pid_t pid = fork();
	if(pid < 0){
		abort();
	}
	if(pid > 0){
		path_destroy(exp);
		return pid;
	}else{
		if(execv(ex, cmd->array) < 0){
			fprintf(stderr, "Unable to spawn process: %s\n", strerror(errno));
			abort();
		}
	}
	return 0;
}

pid_t* cmd_execute_list(Cmd_List* cmd){
	pid_t* pid = (pid_t*)local_alloc(sizeof(pid_t)*cmd->tracker);
	for(size_t i=0;i<cmd->tracker; i++){
		pid[i] = cmd_execute(cmd->array[i]);
	}
	return pid;
}

static void capture_return(Process* process){
	static int loc_ret = INIT_P_RETURN;
    struct timeval tv;
    gettimeofday(&tv, NULL);
    suseconds_t c = tv.tv_usec;
	waitpid(process->pid, &loc_ret, 0);
    gettimeofday(&tv, NULL);
    process->time = tv.tv_usec - c;
	process->ret_status = WEXITSTATUS(loc_ret);
}

Process* spawn_process(Cmd* cmd){
	pthread_t* monitor = (pthread_t*)static_alloc(sizeof(pthread_t));
	Process* proc = (Process*)static_alloc(sizeof(Process));
	pid_t p = cmd_execute(cmd);
	if(p > 0){
		proc->pid = p;
		proc->ret_status = INIT_P_RETURN;
        proc->time = 0;
		if(pthread_create(monitor, NULL, (void*)&capture_return, proc)){
			fprintf(stderr, "Unable to create thread: %s\n", strerror(errno));
		}
	}
	return proc;
}

Process_View* spawn_process_list(Cmd_List* cmd){
	Process_View* procs = (Process_View*)static_alloc(sizeof(Process_View));
	procs->array = (Process**)static_alloc(sizeof(Process*)*cmd->tracker);
	procs->size = cmd->tracker;

	for(size_t i=0;i<cmd->tracker; i++){
		procs->array[i] = spawn_process(cmd->array[i]);
	}
	return procs;
}

void wait_on_process(Process* proc){
	while(true){
		if(proc->ret_status != INIT_P_RETURN){
			break;
		}
	}
	return;
}

void wait_on_process_list(Process_View* procs){
	bool exit = false;
	while(!exit){
		exit = true;
		sleep(1);
		for(size_t i=0;i<procs->size;i++){
			if(procs->array[i]->ret_status == INIT_P_RETURN){
				exit = false;
			}
		}
	}
	return;
}

char* get_sha512(char* string){
#ifdef _WIN32 
	return NULL; // not implemented yet
#endif
	char stdin_buffer[1024];
#ifdef __APPLE__
	sprintf(stdin_buffer, "sha512 -s ");
	strcat(stdin_buffer, string);
#elif __linux__
	sprintf(stdin_buffer, "echo \"");
	strcat(stdin_buffer, string);
	strcat(stdin_buffer, "\" | sha512sum");
#endif
	FILE* s = popen(stdin_buffer, "r");
	if(s == NULL) return NULL;
	char* hash = (char*)local_alloc(sizeof(char)*1024);
	fread(hash, sizeof(char), 1024, s);
#ifdef __linux 
	*(strchr(hash, ' ')) = '\0';
#else
	*(strchr(hash, '\n')) = '\0';
#endif
	pclose(s);
	return hash;
}

char* get_sha512_from_file(char* file){
#ifdef _WIN32 
	return NULL; // not implemented yet
#endif
	char stdin_buffer[1024];
#ifdef __APPLE__
	sprintf(stdin_buffer, "sha512 --quiet ");
#elif __linux__
	sprintf(stdin_buffer, "sha512sum ");
#endif
	strcat(stdin_buffer, file);
	FILE* s = popen(stdin_buffer, "r");
	if(s == NULL) return NULL;
	char* hash = (char*)local_alloc(sizeof(char)*1024);
	fread(hash, sizeof(char), 1024, s);
#ifdef __linux 
	*(strchr(hash, ' ')) = '\0';
#else
	*(strchr(hash, '\n')) = '\0';
#endif
	pclose(s);
	return hash;
}

char* get_sha256(char* string){
#ifdef _WIN32 
	return NULL; // not implemented yet
#endif
	char stdin_buffer[1024];
#ifdef __APPLE__
	sprintf(stdin_buffer, "sha256 -s ");
	strcat(stdin_buffer, string);
#elif __linux__
	sprintf(stdin_buffer, "echo \"");
	strcat(stdin_buffer, string);
	strcat(stdin_buffer, "\" | sha256sum");
#endif
	FILE* s = popen(stdin_buffer, "r");
	if(s == NULL) return NULL;
	char* hash = (char*)local_alloc(sizeof(char)*1024);
	fread(hash, sizeof(char), 1024, s);
#ifdef __linux 
	*(strchr(hash, ' ')) = '\0';
#else
	*(strchr(hash, '\n')) = '\0';
#endif
	pclose(s);
	return hash;
}

char* get_sha256_from_file(char* file){
#ifdef _WIN32 
	return NULL; // not implemented yet
#endif
	char stdin_buffer[1024];
#ifdef __APPLE__
	sprintf(stdin_buffer, "sha256 --quiet ");
#elif __linux__
	sprintf(stdin_buffer, "sha256sum ");
#endif
	strcat(stdin_buffer, file);
	FILE* s = popen(stdin_buffer, "r");
	if(s == NULL) return NULL;
	char* hash = (char*)local_alloc(sizeof(char)*1024);
	fread(hash, sizeof(char), 1024, s);
#ifdef __linux 
	*(strchr(hash, ' ')) = '\0';
#else
	*(strchr(hash, '\n')) = '\0';
#endif
	pclose(s);
	return hash;
}

char* get_sha1(char* string){
#ifdef _WIN32 
	return NULL; // not implemented yet
#endif
	char stdin_buffer[1024];
#ifdef __APPLE__
	sprintf(stdin_buffer, "sha1 -s ");
	strcat(stdin_buffer, string);
#elif __linux__
	sprintf(stdin_buffer, "echo \"");
	strcat(stdin_buffer, string);
	strcat(stdin_buffer, "\" | sha1sum");
#endif
	FILE* s = popen(stdin_buffer, "r");
	if(s == NULL) return NULL;
	char* hash = (char*)local_alloc(sizeof(char)*1024);
	fread(hash, sizeof(char), 1024, s);
#ifdef __linux 
	*(strchr(hash, ' ')) = '\0';
#else
	*(strchr(hash, '\n')) = '\0';
#endif
	pclose(s);
	return hash;
}

char* get_sha1_from_file(char* file){
#ifdef _WIN32
	return NULL; // not implemented yet
#endif 
	char stdin_buffer[1024];
#ifdef __APPLE__
	sprintf(stdin_buffer, "sha1 --quiet ");
#elif __linux__
	sprintf(stdin_buffer, "sha1sum ");
#endif
	strcat(stdin_buffer, file);
	FILE* s = popen(stdin_buffer, "r");
	if(s == NULL) return NULL;
	char* hash = (char*)local_alloc(sizeof(char)*1024);
	fread(hash, sizeof(char), 1024, s);
#ifdef __linux 
	*(strchr(hash, ' ')) = '\0';
#else
	*(strchr(hash, '\n')) = '\0';
#endif
	pclose(s);
	return hash;
}

char* read_file(char* file){
	FILE* fp = fopen(file, "r");
	if(!fp){
		ERROR("READ FILE", "Cannot open %s: %s", file, strerror(errno));
		return NULL;
	}
	fseek(fp, 0, SEEK_END);
	int size = ftell(fp);
	fseek(fp, 0, SEEK_SET);
	char* buffer = (char*)local_alloc(sizeof(char)*size+1);
	fread(buffer, sizeof(char), size, fp);
	buffer[size] = '\0';
	fclose(fp);
	ARRAY_SIZE(buffer) = size;
	return buffer;
}

void  write_file(char* file, char* content){
	FILE* fp = fopen(file, "w");
	if(!fp){
		fprintf(stderr, "Cannot open file: %s\n", strerror(errno));
		exit(errno);
	}
	fwrite(content, sizeof(char), strlen(content), fp);
	fclose(fp);
}

bool folder_exist(char* path){
	DIR* d = opendir(path);
	if(errno == ENOENT) return false;
	return true;
}

bool file_exist(char* path){
	if(access(path, F_OK) != 0) return false;
	return true;
}

bool file_has_changed(char* filename){
	bool changed = false;
	char* hash = get_sha1_from_file(filename);
	char* buffer = local_alloc(sizeof(char)*256);
	strcat(buffer, HASH_PREFIX".");
	strcat(buffer, filename);
	strcat(buffer, "_hash");
	if(file_exist(buffer)){
		char* old_hash = read_file(buffer);
		if(strcmp(hash, old_hash) != 0){
			changed = true;
			write_file(buffer, hash);
		}
	}else{
		write_file(buffer, hash);
	}
	return changed;
}

char* shell_get_stdout(char* cmd, size_t size){
	FILE* fp = popen(cmd, "r");
	char* p = (char*)local_alloc(sizeof(char)*size+1);
	fread(p, sizeof(char), size, fp);
	p[size] = '\0';
	if(strchr(p, '\n')) *(strchr(p, '\n')) = '\0';
	pclose(fp);
	return p;
}

int shell_run_command(char* cmd){
	printf("[Shell]: [%s]\n", cmd);
	FILE* fp = popen(cmd, "w");
	int ret_status = 0;
	for(;;){
		ret_status = pclose(fp);
		if(ret_status != -1) break;
	}
	return WEXITSTATUS(ret_status);
}

int shell_run_imp(char* cmd[]){
	int size = 0;
	int i=0;
	while(cmd[i] != NULL){
		size += strlen(cmd[i]);
		i+=1;
	}
	char* buffer = (char*)local_alloc(sizeof(char)*size+8);
	for(int j = 0;j < i; j++){
		strcat(buffer, cmd[j]);
	}
	int ret = shell_run_command(buffer);
	local_free(buffer);
	return ret;
}

void make_folder_if_not_exist(char* path){
	DIR* dir = opendir(path);
	if(errno == ENOENT){
		Cmd cmd = {0};
		cmd_set(cmd, "mkdir", path);
		wait_on_process(spawn_process(&cmd));
		cmd_destroy(&cmd);
		return;
	}else if(dir){
		closedir(dir);
	}
}

Folder* grep_from_dir(char* path, char* needle){
	Folder* s = get_dir_content(path);
	char** buffer = (char**)freeze_ptr(local_alloc(sizeof(char*)*s->tracker));
	size_t nt = 0;
	for(size_t i=0;i<s->tracker; i++){
		if(strstr(s->contents_name[i], needle) != NULL){
			buffer[nt] = s->contents_name[i];
			nt += 1;
		}else{
			local_free(release_ptr(buffer[nt]));
			buffer[nt] = NULL;
		}
	}
	local_free(release_ptr(s->contents_name));
	s->contents_name = buffer;
	s->size = s->tracker;
	s->tracker = nt;
	return s;
}


void folder_destroy(Folder* folder){
	if(!allocator.enabled) {
        WARNING("folder_destroy: Allocator not initialized, you must handle the deallocation by yourself!", NULL);
        return;
    }
	for(size_t i=0; i < folder->size; i++){
		if(folder->contents_name[i] != NULL){
			local_free(release_ptr(folder->contents_name[i]));
		}
	}
	local_free(release_ptr(folder->contents_name));
	local_free(release_ptr(folder));
}

Folder* get_dir_content(char* path){
	Folder* f = (Folder*)freeze_ptr(local_alloc(sizeof(Folder)));
	f->tracker = 0;
	f->size = DEFAULT_FOLDER_SIZE;
	f->contents_name = (char**)freeze_ptr(local_alloc(sizeof(char*)*f->size));

	DIR* dir = NULL;
	struct dirent *e = NULL;
	dir = opendir(path);
	if(dir == NULL) return NULL;

	while((e = readdir(dir)) != NULL){
		char* name = (char*)freeze_ptr(local_alloc(sizeof(char)*strlen(e->d_name)+1));
		strcpy(name, e->d_name);
		f->contents_name[f->tracker] = name;
		f->tracker += 1;
		if(f->tracker >= f->size){
			char** old = f->contents_name;
			f->contents_name = (char**)freeze_ptr(local_alloc(sizeof(char*)*f->size*2));
			f->size *= 2;
			for(size_t i=0;i<f->tracker;i++){
				f->contents_name[i] = old[i];
			}
			local_free(release_ptr(old));
		}
	}
	closedir(dir);
	return f;
}

bool is_file_present(char* path, char* name){
	Folder* f = get_dir_content(path);
	bool found = false;
	for(size_t i=0;i<f->tracker; i++){
		f->contents_name[i][strlen(f->contents_name[i])-1] = '\0';
		if(strcmp(f->contents_name[i], name) == 0){
			found = true;
			break;
		}
	}
	folder_destroy(f);
	return found;
}

bool is_vow(char c){
    switch(c){
    case 'a':
    case 'e':
    case 'i':
    case 'o':
    case 'u':
        return true;
    default: break;
    }
    return false;
}

char gen_vow(){
    char c;
    for(;;){
        c = 'a' + (rand() % ('z' - 'a'));
        if(is_vow(c)){
            return c;
        }
    }
    return 'a';
}
char gen_cons(){
    char c;
    for(;;){
        c = 'a' + (rand() % ('z' - 'a'));
        if(!is_vow(c)){
            return c;
        }
    }
    return 'z';
}
char gen_char(){
    return 'a' + (rand() % ('z' - 'a'));
}

char* gen_word_imp(C_Type type[]){
    int len = 0;
    while(type[len] != (C_Type)END) len += 1;
    char* str = (char*)local_alloc(sizeof(char)*len);
    for(int i=0;i<len;i++){
        if(type[i] == V){
            str[i] = gen_vow();
        }else if(type[i] == C){
            str[i] = gen_cons();
        }else{
            str[i] = gen_char();
        }
    }
    return str;
}

#endif
#endif // BUILDER_H

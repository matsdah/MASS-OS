#include "../include/userlib.h"
#include "../include/shell.h"
#include "../include/test_util.h"

int64_t kill_cmd(int argc, char *argv[]){
    if(argc != 1){
        shellPrintError("uso: kill <pid>\n");
        return -1;
    }

    int64_t pid = satoi(argv[0]);
    if(!is_valid_uint(argv[0])){
        shellPrintError("PID invalido\n");
        return -1;
    }

    if(sys_kill((uint64_t)pid) < 0){
        shellPrintError("No se pudo terminar: PID inexistente o protegido\n");
        return -1;
    }

    shellPrintString("Proceso ");
    char buf[16];
    num_to_str((uint64_t)pid, buf, 10);
    shellPrintString(buf);
    shellPrintString(" terminado.\n");

    return 0;
}

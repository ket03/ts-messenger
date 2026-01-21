#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include <teamspeak/public_definitions.h>
#include <teamspeak/public_errors.h>
#include <teamspeak/serverlib.h>


int main() {
    struct ServerLibFunctions funcs;
    memset(&funcs, 0, sizeof(struct ServerLibFunctions));

    unsigned int error;
    if ((error = ts3server_initServerLib(&funcs, LogType_CONSOLE, NULL)) != ERROR_ok) {
        printf("Error initializing TeamSpeak library\n");
        return -1;
    }
    printf("Success initializing Teamspeak library");
    


    uint64 server_id;
    if ((error = ts3server_createVirtualServer(9987, "0.0.0.0, ::", "TeamSpeak SDK TestServer", "", 2, &server_id)) != ERROR_ok) {
        printf("Error creating virtual server");
        return -1;
    }
    printf("Succcess creating virtual server");
    getchar()


    printf("Stopping virtual server");
    ts3server_stopVirtualServer(server_id);
    printf("destroying library");
    ts3server_destroyServerLib();
    printf("Success stopping and deleting");

    return 1;
}
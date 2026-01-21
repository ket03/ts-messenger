#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdbool.h>

#include <teamspeak/public_definitions.h>
#include <teamspeak/public_errors.h>
#include <teamspeak/serverlib.h>


void onClientConnected(uint64 serverID, anyID clientID, uint64 channelID, unsigned int* removeClientError) {
    printf("Client %u joined channel %llu on virtual server %llu\n", clientID, (unsigned long long)channelID, (unsigned long long)serverID);
}

void onClientDisconnected(uint64 serverID, anyID clientID, uint64 channelID) {
    printf("Client %u left channel %llu on virtual server %llu\n", clientID, (unsigned long long)channelID, (unsigned long long)serverID);
}

void onClientMoved(uint64 serverID, anyID clientID, uint64 oldChannelID, uint64 newChannelID) {
    printf("Client %u moved from channel %llu to channel %llu on virtual server %llu\n", clientID, (unsigned long long)oldChannelID, (unsigned long long)newChannelID, (unsigned long long)serverID);
}

void onChannelCreated(uint64 serverID, anyID invokerClientID, uint64 channelID) {
    printf("Channel %llu created by %u on virtual server %llu\n", (unsigned long long)channelID, invokerClientID, (unsigned long long)serverID);
}

void onChannelEdited(uint64 serverID, anyID invokerClientID, uint64 channelID) {
    printf("Channel %llu edited by %u on virtual server %llu\n", (unsigned long long)channelID, invokerClientID, (unsigned long long)serverID);
}

void onChannelDeleted(uint64 serverID, anyID invokerClientID, uint64 channelID) {
    printf("Channel %llu deleted by %u on virtual server %llu\n", (unsigned long long)channelID, invokerClientID, (unsigned long long)serverID);
}

void onClientStartTalkingEvent(uint64 serverID, anyID clientID) {
    printf("onClientStartTalkingEvent serverID=%llu, clientID=%u\n", (unsigned long long)serverID, clientID);
}

void onClientStopTalkingEvent(uint64 serverID, anyID clientID) {
    printf("onClientStopTalkingEvent serverID=%llu, clientID=%u\n", (unsigned long long)serverID, clientID);
}

bool onUserLoggingMessageEvent(const char* logMessage, int logLevel, const char* logChannel, uint64 logID, const char* logTime, const char* completeLogString) {
    if(logLevel == LogLevel_CRITICAL) {
        puts("Error in UserLoggingMessageEvent");
        return false;
    }
    puts("Success in UserLoggingMessageEvent");
    return true;
}


bool writeKeyPairToFile(const char *fileName, const char* keyPair) {
    FILE *file = fopen(fileName, "w");
    if(file == NULL) {
        printf("Could not open file '%s' for writing keypair\n", fileName);
        return false;
    }

    fputs(keyPair, file);
    if(ferror(file) != 0) {
        fclose(file);
        printf("Error writing keypair to file '%s'.\n", fileName);
        return false;
    }
    fclose(file);

    printf("Wrote keypair '%s' to file '%s'.\n", keyPair, fileName);
    return true;
}


bool readKeyPairFromFile(const char *fileName, char *keyPair) {
    FILE *file = fopen(fileName, "r");
    if(file == NULL) {
        printf("Could not open file '%s' for reading keypair\n", fileName);
        return false;
    }

    fgets(keyPair, BUFSIZ, file);
    if(ferror(file) != 0) {
        fclose(file);
        printf("Error reading keypair from file '%s'.\n", fileName);
        return false;
    }
    fclose(file);

    printf("Read keypair '%s' from file '%s'.\n", keyPair, fileName);
    return true;
}


bool initializeServerLib(struct ServerLibFunctions *funcs) {
    memset(funcs, 0, sizeof(struct ServerLibFunctions));
    funcs->onClientConnected         = onClientConnected;
    funcs->onClientDisconnected      = onClientDisconnected;
    funcs->onClientMoved             = onClientMoved;
    funcs->onChannelCreated          = onChannelCreated;
    funcs->onChannelEdited           = onChannelEdited;
    funcs->onChannelDeleted          = onChannelDeleted;
    funcs->onUserLoggingMessageEvent = onUserLoggingMessageEvent;
    funcs->onClientStartTalkingEvent = onClientStartTalkingEvent;
    funcs->onClientStopTalkingEvent  = onClientStopTalkingEvent;

    unsigned int error = ts3server_initServerLib(funcs, LogType_FILE | LogType_CONSOLE | LogType_USERLOGGING, NULL);
    if (error != ERROR_ok) {
        char* errormsg;
        printf("Error initializing serverlib - %s\n", errormsg);
        ts3server_freeMemory(errormsg);
        return false;
    }
    
    puts("Success initializing Teamspeak library");
    return true;
}


void buildKeyPairFileName(char *filename, const char *port) {
    strcpy(filename, "keypair_");
    strcat(filename, port);
    strcat(filename, ".txt");
}


void loadOrCreateKeyPair(const char *filename, char *buffer, const char **keyPair) {
    if(readKeyPairFromFile(filename, buffer)) {
        *keyPair = buffer;
    } else {
        *keyPair = "";
    }
}


bool createVirtualServerInstance(uint64 *server_id, const char *keyPair) {
    unsigned int error = ts3server_createVirtualServer(9987, "0.0.0.0, ::", "TeamSpeak SDK TestServer", keyPair, 8, server_id);
    if (error != ERROR_ok) {
        char* errormsg;
        printf("Error creating virtual server - %s\n", errormsg);
        ts3server_freeMemory(errormsg);
        return false;
    }
    
    puts("Success creating virtual server");
    return true;
}


bool saveKeyPairIfNeeded(const uint64 *server_id, const char *buffer, const char *filename) {
    if(!*buffer) {
        char *keyPair;
        unsigned int error = ts3server_getVirtualServerKeyPair(*server_id, &keyPair);
        if(error != ERROR_ok) {
            char* errormsg;
            if(ts3server_getGlobalErrorMessage(error, &errormsg) == ERROR_ok) {
                printf("Error querying keyPair - %s\n", errormsg);
                ts3server_freeMemory(errormsg);
            }
            return false;
        }

        bool writeSuccess = writeKeyPairToFile(filename, keyPair);
        ts3server_freeMemory(keyPair);
        return writeSuccess;
    }
    
    return true;
}


bool configureServerSettings(const uint64 *server_id) {
    unsigned int error = ts3server_setVirtualServerVariableAsString(*server_id, VIRTUALSERVER_WELCOMEMESSAGE, "Hello TeamSpeak 3");
    if(error != ERROR_ok) {
        printf("Error setting server welcomemessage: %d\n", error);
        return false;
    }

    error = ts3server_setVirtualServerVariableAsString(*server_id, VIRTUALSERVER_PASSWORD, "secret");
    if(error != ERROR_ok) {
        printf("Error setting server password: %d\n", error);
        return false;
    }

    error = ts3server_flushVirtualServerVariable(*server_id);
    if(error != ERROR_ok) {
        printf("Error flushing server variables: %d\n", error);
        return false;
    }
    
    return true;
}


bool configureChannelCodecQuality(const uint64 *server_id) {
    uint64* channelList = NULL;
    unsigned int error = ts3server_getChannelList(*server_id, &channelList);
    if (error != ERROR_ok) {
        printf("Couldn't get channel list: %d\n", error);
        return false;
    }
    
    for (uint64* channelIDPtr = channelList; *channelIDPtr != (uint64)NULL; ++channelIDPtr) {
        error = ts3server_setChannelVariableAsInt(*server_id, *channelIDPtr, CHANNEL_CODEC_QUALITY, 10);
        if (error != ERROR_ok) {
            printf("Couldn't set channel codec quality: %d\n", error);
            ts3server_freeMemory(channelList);
            return false;
        }
        
        error = ts3server_flushChannelVariable(*server_id, *channelIDPtr);
        if (error != ERROR_ok && error != ERROR_ok_no_update) {
            printf("Error flushing channel variables: %d\n", error);
            ts3server_freeMemory(channelList);
            return false;
        }
    }
    
    ts3server_freeMemory(channelList);
    return true;
}


bool shutdownVirtualServer(const uint64 *server_id) {
    unsigned int error = ts3server_stopVirtualServer(*server_id);
    if(error != ERROR_ok) {
        char* errormsg;
        printf("Error stopping virtual server: %s\n", errormsg);
        ts3server_freeMemory(errormsg);
        return false;
    }
    return true;
}


bool destroyServerLib(void) {
    unsigned int error = ts3server_destroyServerLib();
    if(error != ERROR_ok) {
        char* errormsg;
        printf("Error destroying server lib: %s\n", errormsg);
        ts3server_freeMemory(errormsg);
        return false;
    }
    return true;
}


int main(void) {
    char filename[20];
    char buffer[BUFSIZ] = {0};
    const char *keyPair;
    uint64 server_id;
    struct ServerLibFunctions funcs;

    if (!initializeServerLib(&funcs))
        return -1;

    buildKeyPairFileName(filename, "9987");
    loadOrCreateKeyPair(filename, buffer, &keyPair);

    if (!createVirtualServerInstance(&server_id, keyPair))
        return -1;

    if (!saveKeyPairIfNeeded(&server_id, buffer, filename))
        return -1;

    if (!configureServerSettings(&server_id))
        return 1;

    if (!configureChannelCodecQuality(&server_id))
        return -1;

    puts("\n--- Press Return to shutdown server and exit ---");
    getchar();

    if (!shutdownVirtualServer(&server_id))
        return -1;

    if (!destroyServerLib())
        return -1;

    return 0;
}
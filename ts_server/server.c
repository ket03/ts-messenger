#include <string.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>

#include <teamspeak/public_definitions.h>
#include <teamspeak/public_errors.h>
#include <teamspeak/serverlib.h>

int load_env(const char* filename, unsigned int* port, char** password) {
    FILE* file = fopen(filename, "r");
    if (!file) return 0;

    char* port_str = NULL;
    char line[64];

    while (fgets(line, sizeof(line), file)) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0' || line[0] == '#') continue;

        char* eq = strchr(line, '=');
        if (!eq) continue;

        *eq = '\0';
        const char* key = line;
        const char* value = eq + 1;

        if (strcmp(key, "PORT") == 0) {
            free(port_str);
            port_str = strdup(value);
        } else if (strcmp(key, "PASSWORD") == 0) {
            free(*password);
            *password = strdup(value);
        }
    }
    fclose(file);

    if (port_str) {
        *port = (unsigned int)atoi(port_str);
        free(port_str);
    }

    if (*port && *password)
        return 1;

    puts("Error reading .env file");
    free(*password); *password = NULL;
    return 0;
}

void onClientConnected(uint64 serverID, anyID clientID, uint64 channelID, unsigned int* removeClientError) {
    printf("\nClient %u joined server\n", clientID);

    char* nickname = NULL;
    int inputMuted = 0;

    if(ts3server_getClientVariableAsString(serverID, clientID, CLIENT_NICKNAME, &nickname) == ERROR_ok) {
        printf("Nickname: '%s'\n", nickname);
        ts3server_freeMemory(nickname);
    } else puts("Error getting client nickname");

    if(ts3server_getClientVariableAsInt(serverID, clientID, CLIENT_INPUT_MUTED, &inputMuted) == ERROR_ok)
        printf("Microphone status: %s\n", inputMuted == MUTEINPUT_MUTED ? "MUTED" : "ACTIVE");
}

void onClientDisconnected(uint64 serverID, anyID clientID, uint64 channelID) {
    printf("\nClient %u left channel %lu on virtual server %lu\n", clientID, channelID, serverID);
}

void onChannelCreated(uint64 serverID, anyID invokerClientID, uint64 channelID) {
    uint64* channels;
    if (ts3server_getChannelList(serverID, &channels) == ERROR_ok) {
        for (int i = 0; channels[i] != 0; i++)
            printf("Channel ID: %lu\n", channels[i]);
        ts3server_freeMemory(channels);
    }
}

void onClientMoved(uint64 serverID, anyID clientID, uint64 oldChannelID, uint64 newChannelID) {
    printf("User %u moved from %lu channel to %lu channel", clientID, oldChannelID, newChannelID);
}

void onChannelDeleted(uint64 serverID, anyID invokerClientID, uint64 channelID) {
    uint64* channels;
    printf("deleted %lu channel\n", channelID);
    if (ts3server_getChannelList(serverID, &channels) == ERROR_ok) {
        puts("Channel list:");
        for (int i = 0; channels[i] != 0; i++)
            printf("Channel ID: %lu\n", channels[i]);
        ts3server_freeMemory(channels);
    }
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

    printf("Keypair saved to file '%s'.\n", fileName);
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

    printf("Keypair loaded from file '%s'.\n", fileName);
    return true;
}

bool initializeServerLib(struct ServerLibFunctions *funcs) {
    funcs->onClientConnected         = onClientConnected;
    funcs->onClientDisconnected      = onClientDisconnected;
    funcs->onChannelCreated          = onChannelCreated;
    funcs->onChannelDeleted          = onChannelDeleted;
    funcs->onClientMoved             = onClientMoved;

    if (ts3server_initServerLib(funcs, LogType_NONE, NULL) != ERROR_ok) {
        puts("Error initializing serverlib");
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
    if(readKeyPairFromFile(filename, buffer))
        *keyPair = buffer;
    else *keyPair = "";
}

bool createVirtualServerInstance(uint64 *server_id, const char *keyPair, unsigned int port) {
    if (ts3server_createVirtualServer(port, "0.0.0.0, ::", "TeamSpeak server", keyPair, 8, server_id) != ERROR_ok) {
        puts("Error creating virtual server");
        return false;
    }

    puts("Success created virtual server");
    return true;
}

bool saveKeyPairIfNeeded(const uint64 *server_id, const char *buffer, const char *filename) {
    if(!*buffer) {
        char *keyPair;
        if(ts3server_getVirtualServerKeyPair(*server_id, &keyPair) != ERROR_ok) {
            puts("Error saving key pair");
            return false;
        }

        bool writeSuccess = writeKeyPairToFile(filename, keyPair);
        ts3server_freeMemory(keyPair);
        return writeSuccess;
    }
    puts("Success saved key pair");
    return true;
}


bool configureServerSettings(const uint64 *server_id, const char* password) {
    if(ts3server_setVirtualServerVariableAsString(*server_id, VIRTUALSERVER_PASSWORD, password) != ERROR_ok) {
        puts("Error setting server password");
        return false;
    }

    if(ts3server_flushVirtualServerVariable(*server_id) != ERROR_ok) {
        puts("Error flushing server variables");
        return false;
    }

    puts("Success configured server settings");
    return true;
}


bool configureChannelCodecQuality(const uint64 *server_id) {
    uint64* channelList = NULL;
    if (ts3server_getChannelList(*server_id, &channelList) != ERROR_ok) {
        puts("Couldn't get channel list");
        return false;
    }
    
    for (uint64* channelIDPtr = channelList; *channelIDPtr != (uint64)NULL; ++channelIDPtr) {
        if (ts3server_setChannelVariableAsInt(*server_id, *channelIDPtr, CHANNEL_CODEC_QUALITY, 10) != ERROR_ok) {
            puts("Couldn't set channel codec quality");
            ts3server_freeMemory(channelList);
            return false;
        }
        
        unsigned int error = ts3server_flushChannelVariable(*server_id, *channelIDPtr);
        if (error != ERROR_ok && error != ERROR_ok_no_update) {
            puts("Error flushing channel variables");
            ts3server_freeMemory(channelList);
            return false;
        }
    }
    
    ts3server_freeMemory(channelList);
    return true;
}


bool shutdownVirtualServer(const uint64 *server_id) {
    puts("Shutdowning virtual server");
    if(ts3server_stopVirtualServer(*server_id) != ERROR_ok) {
        puts("Error stopping virtual server");
        return false;
    }
    return true;
}


bool destroyServerLib() {
    puts("Destroying serverlib");
    if(ts3server_destroyServerLib() != ERROR_ok) {
        puts("Error destroying server lib");
        return false;
    }
    return true;
}


int main() {
    puts("TeamSpeak 3 Server Starting...");

    char filename[20];
    char buffer[BUFSIZ] = {0};
    const char *keyPair;
    uint64 server_id;
    struct ServerLibFunctions funcs = {0};
    unsigned int port;
    char *password = NULL;
    char port_char[6];

    if (!initializeServerLib(&funcs))
        exit(-1);

    if (!load_env(".env", &port, &password))
        exit(-1);

    sprintf(port_char, "%u", port);
    buildKeyPairFileName(filename, port_char);
    loadOrCreateKeyPair(filename, buffer, &keyPair);

    if (!createVirtualServerInstance(&server_id, keyPair, port))
        exit(-1);

    if (!saveKeyPairIfNeeded(&server_id, buffer, filename))
        exit(-1);

    if (!configureServerSettings(&server_id, password))
        exit(-1);

    if (!configureChannelCodecQuality(&server_id))
        exit(-1);

    puts("Press q to shutdown server and exit");
    
    while (1) {
        char c = getchar();
        if (c == 'q')
            break;
    }

    shutdownVirtualServer(&server_id);
    destroyServerLib();
    exit(0);
    return 0;
}

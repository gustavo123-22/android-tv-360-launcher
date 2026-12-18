#ifndef TVHOME360_LAUNCH_H
#define TVHOME360_LAUNCH_H

/*
 * Launch-data handoff sent by TV Home 360 to a configured XEX.
 * A receiving app can call xsdk_launch_data(&data, sizeof data), verify
 * data.magic, and later start data.return_path to return to this launcher.
 * The target app must implement this contract; TV Home 360 cannot keep its
 * process alive while another Xbox 360 title is running.
 */
#define TVHOME360_LAUNCH_MAGIC "TVH36001"
#define TVHOME360_RETURN_PATH_BYTES 512

typedef struct {
    char magic[8];
    char return_path[TVHOME360_RETURN_PATH_BYTES];
} TVHome360LaunchData;

#endif

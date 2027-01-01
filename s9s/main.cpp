/*
 * Severalnines Tools
 * Copyright (C) 2016  Severalnines AB
 *
 * This file is part of s9s-tools.
 *
 * s9s-tools is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * S9sTools is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with S9sTools. If not, see <http://www.gnu.org/licenses/>.
 */
#include "library.h"
#include "s9soptions.h"
#include "s9srpcclient.h"
#include "s9sbusinesslogic.h"

#include <stdlib.h>
#include <stdio.h>
#include <signal.h>
#include <locale.h>

#include <unistd.h>
#include "s9srpcreply.h"

//#define DEBUG
//#define WARNING
#include "s9sdebug.h"

void enable_cursor()
{
    printf("\033[?25h");
    fflush(stdout);
}

void intHandler(int dummy) 
{
    enable_cursor();
    printf("\nAborted...\n");
    exit(128);
}

int 
main(int argc, char **argv)
{
    S9sOptions *options = S9sOptions::instance();
    S9sBusinessLogic businessLogic;
    bool        success, finished;
    int         exitStatus;

    setlocale(LC_NUMERIC, getenv("C"));
    setlocale(LC_ALL,     getenv("C"));
    //setlocale(LC_NUMERIC, getenv("LC_NUMERIC"));
    //setlocale(LC_ALL,     getenv("LC_ALL"));

    #if 0
    for (;;)
    {
        S9sString progress = S9sRpcReply::progressBar(true);
        printf("-> %s\n", STR(progress));

        sleep(1);
    }
    #endif

    // Keep the dedicated credential path out of legacy config, state,
    // command-line logging, and verbose request/reply handling.
    if (argc > 1 && S9sString(argv[1]) == "elastic")
    {
        signal(SIGPIPE, SIG_IGN);
        if (!options->readOptions(&argc, argv))
            fprintf(stderr,
                    "Invalid elastic options. See s9s elastic --help.\n"
                    "Administrator certificate syntax: s9s elastic "
                    "--vendor=opensearch "
                    "--admin-cert=enable|check|renew|remove\n");
        else
            businessLogic.executeElastic();
        exitStatus = options->exitStatus();
        S9sOptions::uninit();
        return exitStatus;
    }

    signal(SIGINT, intHandler);

    success = options->readOptions(&argc, argv);
    if (!success)
    {
        if (options->exitStatus() == S9sOptions::ExitOk)
            options->setExitStatus(S9sOptions::BadOptions);
        S9S_DEBUG("readOptions() failed");
        S9S_DEBUG("*** exitStatus: %d", options->exitStatus());
        if (!options->errorString().empty())
        {
            PRINT_ERROR("%s", STR(options->errorString()));
        } else {
            PRINT_ERROR("Error in command line options.");
        }

        goto finalize;
    }
  
    if (getenv("S9S_IGNORE_CONFIG") == NULL)
    {
        if (!options->loadConfigFiles()
            && (!options->configFile().empty()
                || options->getBool("elastic_upgrade_backup")
                || !options->getString("elastic_upgrade_mode").empty()))
        {
            options->setExitStatus(S9sOptions::BadOptions);
            goto finalize;
        }

        if (options->getString("elastic_upgrade_mode").empty()
            || options->configFile().empty())
            options->createConfigFiles();
    }

    // We can create log files after the command line options are processed and
    // the configuration file is loaded. Both can define the log file.
    PRINT_LOG("+++ Program started +++++++++");
    PRINT_LOG("Command line: %s", STR(options->commandLine()));
    PRINT_VERBOSE("Command line options processed.");
    
    if (options->useSyntaxHighlight())
        atexit(enable_cursor);

    options->loadStateFile();

    finished = options->executeInfoRequest();
    if (finished)
        goto finalize;

    //perform_task();
    businessLogic.execute();

finalize:
    exitStatus = options->exitStatus();
    PRINT_VERBOSE("Exiting with exitcode %d.", exitStatus);
    S9S_DEBUG("Exiting with exitcode %d.", exitStatus);
    PRINT_LOG("+++ Exiting with %d +++++++++", exitStatus);

    S9sOptions::uninit();

    return exitStatus;
}


/*
 * Severalnines Tools
 * Copyright (C) 2016-present Severalnines AB
 *
 * This file is part of s9s-tools.
 *
 * s9s-tools is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * s9s-tools is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with s9s-tools. If not, see <http://www.gnu.org/licenses/>.
 */
#include "s9sbusinesslogic.h"

#include "s9sstringlist.h"
#include "s9srpcreply.h"
#include "s9soptions.h"
#include "s9suser.h"
#include "s9saccount.h"
#include "s9stopui.h"
#include "s9sfile.h"
#include "s9srsakey.h"
#include "s9sdir.h"
#include "s9scmongraph.h"
#include "s9smonitor.h"
#include "s9scalc.h"
#include "s9scommander.h"

#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>

//#define DEBUG
//#define WARNING
#include "s9sdebug.h"

/**
 * This method will execute whatever is requested by the user in the command
 * line.
 */
void 
S9sBusinessLogic::execute()
{
    S9sOptions  *options    = S9sOptions::instance();
    S9sString    controller = options->controllerHostName();
    int          port       = options->controllerPort();
    S9sString    path       = options->controllerPath();
    int          clusterId  = options->clusterId();
    bool         useTls     = options->useTls();
    S9sRpcClient client(controller, port, path, useTls);
    bool         success;

    if (options->isControllerPortDefault())
        client.setFallbackPort(S9sOptions::DeprecatedControllerPort);

    /*
     * Authenticating... maybe.
     */
    if (options->isEventOperation() && !options->inputFile().empty())
    {
        //
        // We do not authenticate here, we simply do process an input file.
        //
    } else if (options->isControllerOperation() && options->isPingRequested())
    {
        // No auth here...
    } else if (options->isPasswordResetRequested())
    {
        //
        // We do not authenticate for password reset, the user forgot the 
        // password.
        //
    } else {
        success = client.maybeAuthenticate();
        if (!success && !options->isWatchRequested())
        {
            PRINT_ERROR("%s", STR(client.errorString()));
            return;
        }
    }

    if (options->isClusterOperation())
    {
        /*
         * If the cluster operation requested, like
         * s9s cluster [OPTION]...
         */
        if (options->isPingRequested())
        {
            executeClusterPing(client);
        } else if (options->isListRequested() || options->isStatRequested())
        {
            executeClusterList(client);
        } else if (options->isListDatabasesRequested())
        {
            S9sRpcReply reply;

            success = client.getDatabases();
            reply = client.reply();
            reply.printDatabaseList();
            client.setExitStatus();
        } else if (options->isListConfigRequested())
        {
            S9sRpcReply reply;

            success = client.getClusterConfig();
            reply = client.reply();
            reply.printExtendedConfig();
            client.setExitStatus();
        } else if (options->isChangeConfigRequested())
        {
            success = client.setClusterConfig();
            client.printMessages("OK.", success);
            client.setExitStatus();      
        } else if (options->isCheckHostsRequested())
        {
            client.checkHosts();
            #if 0
            client.printMessages("Checked.", success);
            client.setExitStatus();            
            #else
            S9sRpcReply reply;

            reply = client.reply();
            reply.printCheckHostsReply();
            #endif
        } else if (options->isCreateRequested())
        {
            success = client.createCluster();
            maybeJobRegistered(client, 0, success);
        } else if (options->isSyncRequested())
        {
            success = client.syncClusters();
            maybeJobRegistered(client, 0, success);
        } else if (options->isRegisterRequested())
        {
            success = client.registerCluster();
            maybeJobRegistered(client, 0, success);
        } else if (options->isRollingRestartRequested())
        {
            success = client.rollingRestart();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isEnableRecoveryRequested())
        {
            success = client.enableRecoveryWithJob();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isDisableRecoveryRequested())
        {
            success = client.disableRecoveryWithJob();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isSetReadOnlyRequested())
        {
            success = client.setClusterReadOnly();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isSetReadWriteRequested())
        {
            success = client.disableClusterReadOnly();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isImportConfigRequested())
        {
            success = client.importConfig();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isCollectLogsRequested())
        {
            success = client.collectLogs();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isEnableSslRequested())
        {
            success = client.enableSsl();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isDisableSslRequested())
        {
            success = client.disableSsl();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isSetupAuditLoggingRequested())
        {
            success = client.setupAuditLogging(clusterId);
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isSetupLogRotateRequested())
        {
            success = client.setupLogRotate(clusterId);
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isCreateReportRequested())
        {
            success = client.createReport(clusterId);
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isDeployAgentsRequested())
        {
            success = client.deployAgents(clusterId);
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isDeployCmonAgentsRequested())
        {
            success = client.deployCmonAgents(clusterId);
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isUninstallCmonAgentsRequested())
        {
            success = client.uninstallCmonAgents(clusterId);
            maybeJobRegistered(client, clusterId, success);
 
        } else if (options->isAddNodeRequested())
        {
            success = client.createNode();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isAddShardRequested())
        {
            success = client.addShard();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isRemoveShardRequested())
        {
            success = client.removeShard();
            // Reporting maps the refusal's error reply to Failed; a request s9s refused itself stays BadOptions.
            const bool refused =
                !success && options->exitStatus() == S9sOptions::BadOptions;
            maybeJobRegistered(client, clusterId, success);
            if (refused)
                options->setExitStatus(S9sOptions::BadOptions);
        } else if (options->isEditShardRequested())
        {
            success = client.editShard();
            const bool refused =
                !success && options->exitStatus() == S9sOptions::BadOptions;
            maybeJobRegistered(client, clusterId, success);
            if (refused)
            {
                options->setExitStatus(S9sOptions::BadOptions);
            }
        } else if (options->isReinstallNodeRequested())
        {
            success = client.reinstallNode();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isReconfigureNodeRequested())
        {
            success = client.reconfigureNode();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isRemoveNodeRequested())
        {
            success = client.removeNode();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isStopRequested())
        {
            success = client.stopCluster();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isPromoteSlaveRequested())
        {
            success = client.promoteSlave();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isDemoteNodeRequested())
        {
            success = client.demoteNode();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isStartRequested())
        {
            success = client.startCluster();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isDropRequested())
        {
            executeDropCluster(client, clusterId);
        } else if (options->isCreateAccountRequested())
        {
            success = client.createAccount();
            client.printMessages("Created.", success);
            client.setExitStatus();
        } else if (options->isGrantRequested())
        {
            success = client.grantPrivileges(
                    options->account(), 
                    options->privileges());

            client.printMessages("Grant.", success);
            client.setExitStatus();
        } else if (options->isRevokeRequested())
        {
            success = client.revokePrivileges(
                    options->account(), 
                    options->privileges());

            client.printMessages("Revoke.", success);
            client.setExitStatus();
        } else if (options->isDeleteAccountRequested())
        {
            success = client.deleteAccount();
            client.printMessages("Created.", success);
            client.setExitStatus();
        } else if (options->isCreateDatabaseRequested())
        {
            success = client.createDatabase();
            client.printMessages("Created.", success);
            client.setExitStatus();
        } else if (options->isDeleteDatabaseRequested())
        {
            success = client.createDeleteDatabaseJob();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isAddPublicationRequested())
        {
            success = client.addPublication();
            client.printMessages("Added.", success);
            client.setExitStatus();
        } else if (options->isModifyPublicationRequested())
        {
            success = client.modifyPublication();
            client.printMessages("Updated.", success);
            client.setExitStatus();
        } else if (options->isDropPublicationRequested())
        {
            success = client.dropPublication();
            client.printMessages("Removed.", success);
            client.setExitStatus();
        } else if (options->isListPublicationsRequested())
        {
            success = client.listPublications();
            if (success)
            {
                S9sRpcReply reply = client.reply();
                reply.printPublications();
            }
            client.setExitStatus();
        } else if (options->isAddSubscriptionRequested())
        {
            success = client.addSubscription();
            client.printMessages("Added.", success);
            client.setExitStatus();
        } else if (options->isModifySubscriptionRequested())
        {
            success = client.modifySubscription();
            client.printMessages("Updated.", success);
            client.setExitStatus();
        } else if (options->isDropSubscriptionRequested())
        {
            success = client.dropSubscription();
            client.printMessages("Removed.", success);
            client.setExitStatus();
        } else if (options->isListSubscriptionsRequested())
        {
            success = client.listSubscriptions();
            if (success)
            {
                S9sRpcReply reply = client.reply();
                reply.printSubscriptions();
            }
            client.setExitStatus();
        } else if (options->isAvailableUpgradesRequested())
        {
            S9sRpcReply reply;

            success = client.availableUpgrades();
            reply = client.reply();
            reply.printUpgrades();
            client.setExitStatus();
        } else if (options->isUpgradeClusterRequested())
        {
            success = client.upgradeCluster();
            maybeJobRegistered(client, clusterId, success); 
        } else if (options->isCheckPkgUpgradesRequested())
        {
            success = client.checkPkgUpgrades();
            maybeJobRegistered(client, clusterId, success); 
        } else if(options->isRenewCertRequested())
        {
            success = client.renewCert();
            maybeJobRegistered(client, clusterId, success);
        } else {
            PRINT_ERROR("Operation is not specified.");
        }
    } else if (options->isLogOperation())
    {
        if (options->isListRequested())
        {
            executeLogList(client);
        } else {
            PRINT_ERROR("Operation is not specified.");
        }
    } else if (options->isSheetOperation())
    {
        if (options->isListRequested())
        {
            S9sRpcReply reply;

            success = client.getSpreadsheets();
            reply = client.reply();
            reply.printSheets();
        } else if (options->isStatRequested())
        {
            S9sRpcReply reply;

            success = client.getSpreadsheet();
            reply = client.reply();
            reply.printSheet();
        } else if (options->isCreateRequested())
        {
            success = client.createSpreadsheet();
            client.printMessages("Created.", success);
            client.setExitStatus();
        } else if (options->isEditRequested())
        {
            // s9s sheet --edit --cluster-id=1 "spreadsheet 10"
            S9sCalc calc(client);

            if (options->nExtraArguments() != 1)
            {
                PRINT_ERROR(
                    "The command line argument should be the name "
                    "of the spreadsheet.");
            } else {
                calc.setSpreadsheetName(options->extraArgument(0));
                calc.main();
            }
        } else {
            PRINT_ERROR("Operation is not specified.");
        }
    } else if (options->isEventOperation())
    {
        if (options->isListRequested())
        {
            // s9s event --list
            S9sMonitor monitor(client);

            if (!options->outputFile().empty())
                monitor.setOutputFileName(options->outputFile());
            
            if (!options->inputFile().empty())
                monitor.setInputFileName(options->inputFile());

            monitor.main();
        } else if (options->isWatchRequested())
        {
            //s9s event --watch
            S9sMonitor monitor(client, S9sMonitor::WatchNodes);

            if (!options->outputFile().empty())
                monitor.setOutputFileName(options->outputFile());
            
            if (!options->inputFile().empty())
                monitor.setInputFileName(options->inputFile());

            monitor.main();
        } else {
            PRINT_ERROR("Operation is not specified.");
        }
    } else if (options->isNodeOperation())
    {
        if (options->isStatRequested() && !options->graph().empty())
        {
            executeNodeGraph(client);
        } else if (options->isListRequested() || options->isStatRequested())
        {
            executeNodeList(client);
        } else if (options->isSetRequested())
        {
            executeNodeSet(client);
        } else if (options->isListConfigRequested())
        {
            executeConfigList(client);
        } else if (options->isChangeConfigRequested())
        {
            success = client.setConfig();
            client.printMessages("OK.", success);
            client.setExitStatus();  
        } else if (options->isUnsetConfigRequested())
        {
            success = client.unsetConfig();
            client.printMessages("OK.", success);
            client.setExitStatus();  
        } else if (options->isPullConfigRequested())
        {
            executePullConfig(client);
        } else if (options->isStartRequested())
        {
            success = client.startNode();
            maybeJobRegistered(client, clusterId, success); 
        } else if (options->isStopRequested())
        {
            success = client.stopNode();
            maybeJobRegistered(client, clusterId, success); 
        } else if (options->isRestartRequested())
        {
            success = client.restartNode();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isRebootRequested())
        {
            success = client.rebootHost();
            maybeJobRegistered(client, clusterId, success); 
        } else if (options->isRegisterRequested())
        {
            success = client.registerHost();
            maybeJobRegistered(client, clusterId, success); 
        } else if (options->isUnregisterRequested()) 
        {
            success = client.unregisterHost();
            client.printMessages("Unregistered.", success);
            client.setExitStatus();
        } else if (options->isInspectRequested())
        {
            success = client.inspectHost();
            maybeJobRegistered(client, clusterId, success); 
        } else if (options->isSetReadOnlyRequested())
        {
            success = client.setNodeReadOnly();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isEnableBinaryLogging())
        {
            success = client.enableBinaryLogging();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isConfigureWal())
        {
            success = client.configureWal();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isSetReadWriteRequested())
        {
            success = client.setNodeReadWrite();
            maybeJobRegistered(client, clusterId, success); 
        } else {
            PRINT_ERROR("Operation is not specified.");
        }
    } else if (options->isScriptOperation())
    {
        if (options->isTreeRequested())
        {
            executeScriptTree(client);
        } else if (options->isExecuteRequested())
        {
            executeExecute(client);
        } else if (options->isRunRequested())
        {
            success = client.executeCdtEntry();
            maybeJobRegistered(client, 0, success);
        } else if (options->isSystemRequested())
        {
            executeSystemCommand(client);
        } else {
            PRINT_ERROR("Operation is not specified.");
        }
    } else if (options->isTreeOperation())
    {
        if (options->isListRequested())
        {
            S9sRpcReply reply;
            
            client.getTree();
            reply = client.reply();
            reply.printObjectList();
        } else if (options->isTreeRequested())
        {
            S9sRpcReply reply;
            
            success = client.getTree();
            if (success)
            {
                reply = client.reply();
                reply.printObjectTree();
            } else {
                if (options->isJsonRequested())
                    reply.printJsonFormat();
                else
                    PRINT_ERROR("%s", STR(client.errorString()));
            }
        } else if (options->isAccessRequested())
        {
            success = client.checkAccess();
            client.printMessages("Ok", success);
            client.setExitStatus();
        } else if (options->isCatRequested())
        {
            // s9s tree --cat PATH
            S9sRpcReply reply;

            success = client.cat();
            reply = client.reply();
            reply.printCat();
            client.setExitStatus();
        } else if (options->isStatRequested())
        {
            // s9s tree --stat PATH
            S9sRpcReply reply;

            success = client.getObject();
            reply = client.reply();

            reply.printJsonFormat();
            client.setExitStatus();
        } else if (options->isWatchRequested())
        {
            //s9s event --watch
            S9sCommander commander(client);
            commander.main();
        } else if (options->isGetAclRequested())
        {
            S9sRpcReply reply;

            success = client.getAcl();
            reply = client.reply();
            reply.printAcl();
            client.setExitStatus();
        } else if (options->isAddAclRequested())
        {
            success = client.addAcl();
            client.printMessages("Acl is added.", success);
            client.setExitStatus();
        } else if (options->isAddTagRequested())
        {
            success = client.addTag();
            client.printMessages("Tag is added.", success);
            client.setExitStatus();
        } else if (options->isRemoveTagRequested())
        {
            success = client.removeTag();
            client.printMessages("Tag is removed.", success);
            client.setExitStatus();
        } else if (options->isRemoveAclRequested())
        {
            success = client.removeAcl();
            client.printMessages("Acl is removed.", success);
            client.setExitStatus();
        } else if (options->isChOwnRequested())
        {
            success = client.chOwn();
            client.printMessages("Changed.", success);
            client.setExitStatus();
        } else if (options->isMkdirRequested())
        {
            success = client.mkdir();
            client.printMessages("Created.", success);
            client.setExitStatus();
        } else if (options->isSaveRequested())
        {
            success = client.setContent();
            client.printMessages("Saved.", success);
            client.setExitStatus();
        } else if (options->isRmdirRequested())
        {
            success = client.rmdir();
            client.printMessages("Removed.", success);
            client.setExitStatus();
        } else if (options->isMkfileRequested())
        {
            success = client.mkfile();
            client.printMessages("Created.", success);
            client.setExitStatus();
        } else if (options->isDeleteRequested())
        {
            success = client.deleteFromTree();
            client.printMessages("Removed.", success);
            client.setExitStatus();
        } else if (options->isMoveRequested())
        {
            /* 
             * s9s tree --move "/Hungary" "/"
             */
            success = client.renameOrMove();
            client.printMessages("Moved.", success);
            client.setExitStatus();
        } else {
            PRINT_ERROR("Operation is not specified.");
        }
    } else if (options->isControllerOperation())
    {
        if (options->isPingRequested())
        {
            executeControllerPing(client);            
        } else if (options->isCreateSnapshotRequested())
        {
            // s9s controller --create-snapshot
            success = client.createSnapshotJob();
            maybeJobRegistered(client, 0, success);
        } if (options->isEnableCmonHaRequested())
        {
            success = client.enableCmonHa();
            client.printMessages("Enabled.", success);
            client.setExitStatus();
        } else if (options->isListRequested() || options->isStatRequested())
        {
            /*
             * s9s controller --list
             */
            S9sRpcReply reply;

            success = client.getControllers();
            reply = client.reply();
            reply.printControllers();
            client.setExitStatus();
        } else if (options->isGetClusterInfoCacheStatisticsRequested())
        {
            S9sRpcReply reply;

            success = client.getClusterInfoCacheStatistics();
            reply = client.reply();
            reply.printClusterInfoCacheStatistics();
            client.setExitStatus();
        } else if (options->isGetLdapConfigRequested())
        {
            S9sRpcReply reply;

            success = client.getLdapConfig();
            reply = client.reply();
            reply.printLdapConfig();
            client.setExitStatus();
        } else if (options->isSetLdapConfigRequested())
        {
            success = client.setLdapConfig();
            client.printMessages("LDAP configuration was saved.", success);
            client.setExitStatus();
        }
    } else if (options->isServerOperation())
    {
        if (options->isCreateRequested())
        {
            // s9s server --create  
            success = client.createServer();
            maybeJobRegistered(client, 0, success);
        } else if (options->isGetAclRequested())
        {
            S9sRpcReply reply;

            success = client.getAcl();
            reply = client.reply();
            reply.printAcl();
            client.setExitStatus();
        } else if (options->isAddAclRequested())
        {
            success = client.addAcl();
            client.printMessages("Acl is added.", success);
            client.setExitStatus();
        } else if (options->isStartRequested())
        {
            success = client.startServers();
            client.printMessages("Started.", success);
            client.setExitStatus();
        } else if (options->isStopRequested())
        {
            success = client.stopServers();
            client.printMessages("Stopped.", success);
            client.setExitStatus();
        } else if (options->isRegisterRequested())
        {
            /* 
             * Here is an example of the server registration:
             * s9s server --register --servers="lxc://storage01?cdt_path=myservers" --print-json --verbose
             */
            success = client.registerServers();
            client.printServerRegistered(success);
            client.setExitStatus();
        } else if (options->isUnregisterRequested())
        {
            /* 
             * Here is an example of the server unregister:
             * s9s server --unregister --servers="lxc://storage01" 
             */
            success = client.unregisterServers();
            client.printMessages("Unregistered.", success);
            client.setExitStatus();
        } else if (options->isDeleteRequested())
        {
            /* 
             * s9s server --move "/Hungary" "/"
             */
            success = client.deleteFromTree();
            client.printMessages("Deleted.", success);
            client.setExitStatus();
        } else if (options->isListRequested() || options->isStatRequested())
        {
            /*
             * s9s server --list
             */
            S9sRpcReply reply;

            success = client.getServers();
            reply = client.reply();
            reply.printServers();
            client.setExitStatus();
        } else if (options->isListPartitionsRequested())
        {
            /*
             * s9s server --list-partitions
             */
            S9sRpcReply reply;

            success = client.getServers();
            reply = client.reply();
            reply.printPartitions();
            client.setExitStatus();
        } else if (options->isListMemoryRequested())
        {
            /*
             * s9s server --list-memory
             */
            S9sRpcReply reply;

            success = client.getServers();
            reply = client.reply();
            reply.printMemoryBanks();
            client.setExitStatus();
        } else if (options->isListSubnetsRequested())
        {
            /*
             * s9s server --list-subnets
             */
            S9sRpcReply reply;

            success = client.getServers();
            reply = client.reply();
            reply.printSubnets();
            client.setExitStatus();
        } else if (options->isListTemplatesRequested())
        {
            /*
             * s9s server --list-templates
             */
            S9sRpcReply reply;

            success = client.getServers();
            reply = client.reply();
            reply.printTemplates();
            client.setExitStatus();
        } else if (options->isListImagesRequested())
        {
            /*
             * s9s server --list-images
             */
            S9sRpcReply reply;

            success = client.getServers();
            reply = client.reply();
            reply.printImages();
            client.setExitStatus();
        } else if (options->isListRegionsRequested())
        {
            /*
             * s9s server --list-regions
             */
            S9sRpcReply reply;

            success = client.getServers();
            reply = client.reply();
            reply.printRegions();
            client.setExitStatus();
        } else if (options->isListProcessorsRequested())
        {
            /*
             * s9s server --list-processors
             */
            S9sRpcReply reply;

            success = client.getServers();
            reply = client.reply();
            reply.printProcessors();
            client.setExitStatus();
        } else if (options->isListNicsRequested())
        {
            /*
             * s9s server --list-nics
             */
            S9sRpcReply reply;

            success = client.getServers();
            reply = client.reply();
            reply.printNics();
            client.setExitStatus();
        } else if (options->isListDisksRequested())
        {
            /*
             * s9s server --list-nics
             */
            S9sRpcReply reply;

            success = client.getServers();
            reply = client.reply();
            reply.printDisks();
            client.setExitStatus();
        } else if (options->isListContainersRequested())
        {
            /*
             * s9s server --list-containers
             */
            S9sRpcReply reply;

            success = client.getContainers();
            reply = client.reply();
            reply.printContainers();
            client.setExitStatus();
        } else {
            PRINT_ERROR("Operation is not specified.");
        }
    } else if (options->isContainerOperation())
    {
        if (options->isListRequested() || options->isStatRequested())
        {
            /*
             * s9s container --list
             * s9s container --stat
             */
            S9sRpcReply reply;

            success = client.getContainers();
            reply = client.reply();
            reply.printContainers();
            client.setExitStatus();
        } else if (options->isCreateRequested())
        {
            success = client.createContainerWithJob();
            maybeJobRegistered(client, 0, success);
        } else if (options->isDeleteRequested())
        {
            success = client.deleteContainerWithJob();
            maybeJobRegistered(client, 0, success);
        } else if (options->isStopRequested())
        {
            success = client.stopContainerWithJob();
            maybeJobRegistered(client, 0, success);
        } else if (options->isStartRequested())
        {
            success = client.startContainerWithJob();
            maybeJobRegistered(client, 0, success);
        } else {
            PRINT_ERROR("Unimplemented main option in 'container' mode.");
        }
    } else if (options->isJobOperation())
    {
        if (options->isListRequested())
        {
            executeJobList(client);
        } else if (options->isStuckRequested())
        {
            executeJobStuckList(client);
        } else if (options->isFailRequested())
        {
            success = client.createFailJob();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isSuccessRequested())
        {
            success = client.createSuccessJob();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isCloneRequested())
        {
            success = client.cloneJobInstance(options->jobId());
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isLogRequested())
        {
            executeJobLog(client);
        } else if (options->isWaitRequested())
        {
            waitForJob(clusterId, options->jobId(), client);
        } else if (options->isFollowRequested())
        {
            waitForJob(clusterId, options->jobId(), client);
        } else if (options->isDeleteRequested())
        {
            success = client.deleteJobInstance(options->jobId());
            client.printMessages("Deleted.", success);
            client.setExitStatus();
        } else if (options->isEnableRequested())
        {
            success = client.enableJobInstance(options->jobId());
            if (!success || !client.reply().isOk())
            {
                PRINT_ERROR("Failed to enable: %s", STR(client.errorString()));
                options->setExitStatus(S9sOptions::Failed);
                success = false;
            }
        } else if (options->isDisableRequested())
        {
            success = client.disableJobInstance(options->jobId());
            if (!success || !client.reply().isOk())
            {
                PRINT_ERROR("Failed to disable: %s", STR(client.errorString()));
                options->setExitStatus(S9sOptions::Failed);
                success = false;
            }
        } else if (options->isKillRequested())
        {
            success = client.killJobInstance(options->jobId());
            client.printMessages("Signal sent.", success);
            client.setExitStatus();
        } else {
            PRINT_ERROR("Unknown job operation.");
        }
    } else if (options->isBackupOperation())
    {
        if (options->isListRequested() ||
                options->isListFilesRequested() ||
                options->isListDatabasesRequested())
        {
            executeBackupList(client);
            client.setExitStatus();
        } else if (options->isListBinlogBackupsRequested())
        {
            executeBinlogBackupList(client);
            client.setExitStatus();
        } else if (options->isCreateScheduleRequested())
        {
            success = client.createBackupSchedule();
            client.printMessages("Created.", success);
            client.setExitStatus();
        } else if (options->isListSchedulesRequested())
        {
            printBackupSchedules(client);
            client.setExitStatus();
        } else if (options->isDeleteSchedulesRequested())
        {
            if(client.deleteBackupSchedule())
                client.printMessages("Deleted.", true);
        } else if (options->isCreateSnapshotRepositoryRequested())
        {
            success = client.createSnapshotRepository();
            
            client.printMessages(success ? "Created." : "Failed",success);
            client.setExitStatus();
        } else if (options->isListSnapshotRepositoryRequested())
        {
            printSnapshotRepositories(client);
            client.setExitStatus();
        } else if (options->isDeleteSnapshotRepositoryRequested())
        {
            success = deleteSnapshotRepository(client);
            client.printMessages(success ? "Deleted." : "Failed",success);
            client.setExitStatus();
        } else if (options->isListPgBackRestRepositoriesRequested())
        {
            printPgBackRestRepositories(client);
            client.setExitStatus();
        } else if (options->isCreateRequested())
        {
            success = client.createBackup();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isVerifyRequested())
        {
            success = client.verifyBackup();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isDeleteOldRequested())
        {
            success = client.deleteOldBackups();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isDeleteAllRequested())
        {
            success = client.deleteAllBackups();
            maybeJobRegistered(client, clusterId, success);

        } else if (options->isRestoreRequested())
        {
            success = client.restoreBackup();
            // Reporting maps the refusal's error reply to Failed; a request s9s refused itself stays BadOptions.
            const bool refused =
                !success && options->exitStatus() == S9sOptions::BadOptions;
            maybeJobRegistered(client, clusterId, success);
            if (refused)
                options->setExitStatus(S9sOptions::BadOptions);
        } else if (options->isDeleteRequested())
        {
            success = client.deleteBackupRecord();
            client.printMessages("Deleted.", success);
            client.setExitStatus();
        } else if (options->isSaveClusterRequested())
        {
            // s9s backup --save-cluster --cluster-id=1
            success = client.saveCluster();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isRestoreClusterRequested())
        {
            // s9s backup --restore-cluster --input-file=/ak.tgz
            success = client.restoreCluster();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isSaveControllerRequested())
        {
            // s9s backup --save-controller 
            success = client.saveController();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isRestoreControllerRequested())
        {
            // s9s backup --restore-controller --input-file=/ak.tgz
            success = client.restoreController();
            maybeJobRegistered(client, clusterId, success);
        } else {
            PRINT_ERROR("Unknown backup operation.");
            options->setExitStatus(S9sOptions::BadOptions);
        }
    } else if (options->isAlarmOperation())
    {
        if (options->isListRequested())
        {
            S9sRpcReply reply;
            
            client.getAlarms();
            client.setExitStatus();
            reply = client.reply();
            reply.printAlarmList();
        } else if (options->isListHistoryRequested())
        {
            S9sRpcReply reply;

            client.getAlarmHistory();
            client.setExitStatus();
            reply = client.reply();
            reply.printAlarmHistoryList();
        } else if (options->isStatRequested())
        {
            S9sRpcReply reply;
            
            client.getAlarmStatistics();
            client.setExitStatus();
            reply = client.reply();
            reply.printAlarmStatistics();
        } else if (options->isDeleteRequested())
        {
            success = client.ignoreAlarm();
            client.printMessages("Ok.", success);
            client.setExitStatus();
        } else {
            PRINT_ERROR("Operation is not specified.");
        }
    } else if (options->isProcessOperation())
    {
        if (options->isListRequested())
        {
            executeProcessList(client);
        } else if (options->isTopRequested())
        {
            executeTop(client, S9sTopUi::OsProcesses);
        } else if (options->isTopQueriesRequested())
        {
            executeTop(client, S9sTopUi::SqlProcesses);
        } else if (options->isListQueriesRequested())
        {
            S9sRpcReply reply;
            
            client.getSqlProcesses();
            client.setExitStatus();
            reply = client.reply();
            reply.printSqlProcesses();
        } else if (options->isListDigestsRequested())
        {
            S9sRpcReply reply;
            
            client.getTopQueries();
            client.setExitStatus();
            reply = client.reply();
            reply.printTopQueries();
        } else {
            PRINT_ERROR("Unknown process operation.");
        }
    } else if (options->isUserOperation())
    {
        if (options->isWhoAmIRequested())
        {
            S9sRpcReply reply;

            success = client.whoAmI();
            reply = client.reply();
            reply.printUserList();
        } else if (options->isListRequested() || options->isStatRequested())
        {
            executeUserList(client);
        } else if (options->isListGroupsRequested())
        {
            executeGroupList(client);
        } else if (options->isSetRequested())
        {
            success = client.setUser();
            client.printMessages("Ok.", success);
            client.setExitStatus();
        } else if (options->isDeleteRequested())
        {
            success = client.deleteUser();
            client.printMessages("Deleted.", success);
            client.setExitStatus();
        } else if (options->isDisableRequested())
        {
            success = client.disableUser();
            client.printMessages("Ok.", success);
            client.setExitStatus();
        } else if (options->isEnableRequested())
        {
            success = client.enableUser();
            client.printMessages("Ok.", success);
            client.setExitStatus();
        } else if (options->isChangePasswordRequested())
        {
            success = client.setPassword();
            client.printMessages("Ok.", success);
            client.setExitStatus();
        } else if (options->isListKeysRequested())
        {
            executePrintKeys(client);
        } else if (options->isAddKeyRequested())
        {
            success = client.addKey();
            client.printMessages("Ok.", success);
            client.setExitStatus();
        } else if (options->isAddToGroupRequested())
        {
            success = client.addToGroup();
            client.printMessages("Ok.", success);
            client.setExitStatus();
        } else if (options->isRemoveFromGroupRequested())
        {
            success = client.removeFromGroup();
            client.printMessages("Ok.", success);
            client.setExitStatus();
        } else if (options->isSetGroupRequested())
        {
            success = client.setGroup();
            client.printMessages("Ok.", success);
            client.setExitStatus();
        } else if (options->isPasswordResetRequested())
        {
            success = client.resetPassword();
            client.printMessages("Ok.", success);
            client.setExitStatus();
        } else if (options->setUserPreferencesRequested())
        {
            success = client.setUserPreferences();
            client.printMessages(success ? "Ok." : "Failed.", success);
            client.setExitStatus();
        } else if (options->getUserPreferencesRequested())
        {
            success = client.getUserPreferences();
            client.printMessages(success ? "Ok." : "Failed.", success);
            client.setExitStatus();
        } else if (options->deleteUserPreferencesRequested())
        {
            success = client.deleteUserPreferences();
            client.printMessages(success ? "Ok." : "Failed.", success);
            client.setExitStatus();
        } else {
            executeCreateUser(client);
        }
    } else if (options->isGroupOperation())
    {
        if (options->isListRequested())
        {
            executeGroupList(client);
        } else if (options->isCreateRequested())
        {
            success = client.createGroup();
            client.printMessages("Created.", success);
            client.setExitStatus();
        } else if (options->isDeleteRequested())
        {
            success = client.deleteGroup();
            client.printMessages("Deleted.", success);
            client.setExitStatus();
        } else {
            PRINT_ERROR("Operation is not specified.");
        }
    } else if (options->isAccountOperation())
    {
        if (options->isListRequested())
        {
            executeAccountList(client);
            client.setExitStatus();
        } else if (options->isCreateRequested())
        {
            success = client.createAccount();
            client.printMessages("Created.", success);
            client.setExitStatus();
        } else if (options->isGrantRequested())
        {
            success = client.grantPrivileges(
                    options->account(), 
                    options->privileges());

            client.printMessages("Grant.", success);
            client.setExitStatus();
        } else if (options->isRevokeRequested())
        {
            success = client.revokePrivileges(
                    options->account(), 
                    options->privileges());

            client.printMessages("Revoke.", success);
            client.setExitStatus();
        } else if (options->isDeleteRequested())
        {
            success = client.deleteAccount();
            client.printMessages("Created.", success);
            client.setExitStatus();
        } else if (options->isLockRequested())
        {
            S9sAccount account = options->account();
            account.setLocked(true);

            success = client.updateAccount(account);
            client.printMessages("Locked.", success);
            client.setExitStatus();
        } else if (options->isUnlockRequested())
        {
            S9sAccount account = options->account();
            account.setLocked(false);

            success = client.updateAccount(account);
            client.printMessages("Unlocked.", success);
            client.setExitStatus();
        } else if (options->isUpdateRequested())
        {
            success = client.updateAccount(options->account());
            client.printMessages("Updated.", success);
            client.setExitStatus();
        } else {
            PRINT_ERROR("Operation is not specified.");
            options->setExitStatus(S9sOptions::BadOptions);
        }
    } else if (options->isMaintenanceOperation())
    {
        if (options->isCurrentRequested())
        {
            success = client.getCurrentMaintenance();
            client.reply().printCurrentMaintenance();
        } else if (options->isNextRequested())
        {
            success = client.getNextMaintenance();
            client.reply().printNextMaintenance();
        } else if (options->isListRequested())
        {
            executeMaintenanceList(client);
        } else if (options->isCreateRequested())
        {
            executeMaintenanceCreate(client);
        } else if (options->isDeleteRequested())
        {
            success = client.deleteMaintenance();
            client.printMessages("Deleted.", success);
            client.setExitStatus();
        } else if (options->isCreateWithJobRequested())
        {
            success = client.createMaintenanceWithJob();
            maybeJobRegistered(client, clusterId, success); 
        } else {
            PRINT_ERROR("Unknown maintenance operation.");
        }
    } else if (options->isMetaTypeOperation())
    {
        if (options->isListRequested())
        {
            executeMetaTypeList(client);
        } else if (options->isListPropertiesRequested())
        {
            executeMetaTypePropertyList(client);
        } else if (options->isListClusterTypesRequested())
        {
            S9sRpcReply reply;
            
            success = client.getSupportedClusterTypes();
            reply = client.reply();
            reply.printSupportedClusterList();
        } else {
            PRINT_ERROR("Unknown metatype operation.");
        }
    } else if (options->isReportOperation())
    {
        if (options->isListRequested())
        {
            S9sRpcReply reply;

            client.getReports();
            client.setExitStatus();
            reply = client.reply();
            reply.printReportList();
        } else if (options->isListTemplatesRequested())
        {
            S9sRpcReply reply;

            client.getReportTemplates();
            client.setExitStatus();
            reply = client.reply();
            reply.printReportTemplateList();
        } else if (options->isCreateRequested())
        {
            S9sRpcReply reply;
            success = client.generateReport();
            client.setExitStatus();

            reply = client.reply();
            reply.printReport();
        } else if (options->isCatRequested())
        {
            S9sRpcReply reply;
            
            success = client.getReport();
            client.setExitStatus();
            reply = client.reply();
            reply.printReport();
        } else if (options->isDeleteRequested())
        {
            success = client.deleteReport();
            client.printMessages("Deleted.", success);
            client.setExitStatus();  
        } else {
            PRINT_ERROR("Unknown report operation.");
        }
    } else if (options->isReplicationOperation())
    {
        if (options->isListRequested())
        {
            S9sRpcReply reply;
            
            options->setExcludeHostsInfo(false);
            options->setExcludeSheetInfo(true);
            client.getClusters();
            reply = client.reply();
            reply.printReplicationList();
        } else if (options->isStopRequested())
        {
            success = client.stopSlave();
            maybeJobRegistered(client, clusterId, success); 
        } else if (options->isStartRequested())
        {
            success = client.startSlave();
            maybeJobRegistered(client, clusterId, success); 
        } else if (options->isFailoverRequested())
        {
            success = client.failoverMaster();
            maybeJobRegistered(client, clusterId, success); 
        } else if (options->isStageRequested())
        {
            success = client.stageSlave();
            maybeJobRegistered(client, clusterId, success); 
        } else if (options->isToggleSyncRequested())
        {
            success = client.toggleSync();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isPromoteSlaveRequested())
        {
            success = client.promoteReplicationSlave();
            maybeJobRegistered(client, clusterId, success);
        } else if (options->isResetRequested())
        {
            success = client.resetSlave();
            maybeJobRegistered(client, clusterId, success);             
        } else {
            PRINT_ERROR("Unknown replication operation.");
        }
    } else if (options->isDbSchemaOperation())
    {
        if(options->isCalculateDbGrowthRequested()) {
            success = client.calculateDbGrowth();
            maybeJobRegistered(client, 0, success);
        }
        else if(options->isDbGrowthRequested()) {
            success = client.getDbGrowth();
            S9sRpcReply reply = client.reply();
            reply.printDbGrowthList();
        } else {
            PRINT_ERROR("Unknown dbschema operation.");
        }
    } else if (options->isDbVersionsOperation())
    {
        if(options->isListDbVersionsRequested()) {
            S9sString clusterType = options->clusterType();
            S9sString vendor = options->vendor();
            success = client.getDbVersions(clusterType,
                                           vendor,
                                           options->isListDb3dVersionsRequested(),
                                           options->isUseVendorApiRequested());
            S9sRpcReply reply = client.reply();
            reply.printDbVersionsList();
        }
        else if(options->isGetClusterTypes()) {
            success = client.getClusterTypes();
            S9sRpcReply reply = client.reply();
            reply.printClusterTypes();
        }
        else if(options->isGetVendors()) {
            success = client.getVendors();
            S9sRpcReply reply = client.reply();
            reply.printVendors();
        }

        else {
            PRINT_ERROR("Unknown dbversions operation.");
        }

    } else if (options->isCloudCredentialsOperation())
    {
        if(options->isCreateCloudCredential()) {
            S9sString provider = options->cloudProvider();
            success = client.createCloudCredentials(options);
            S9sRpcReply reply = client.reply();
            // The controller's error string is a sentence of its own, so it is
            // printed as it stands instead of getting another period appended.
            if (options->isJsonRequested())
                reply.printJsonFormat();
            else
                reply.isOk() ? ::printf("Cloud credential '%s' saved.\n", STR(options->credentialName())) : 
                               ::printf("Cloud credential could not be saved. Error: %s\n",
                               STR(reply.errorString()));
            client.setExitStatus();
        }
        else if(options->isListCloudCredentials()) {
            success = client.listCloudCredentials();
            S9sRpcReply reply = client.reply();
            reply.printCloudCredentials();
            client.setExitStatus();
        }
        else if(options->isDeleteCloudCredential()) {
            const int id = options->credentialId();
            const S9sString provider = options->cloudProvider();
            success = client.deleteCloudCredentials(id, provider);
            S9sRpcReply reply = client.reply();
            if (options->isJsonRequested())
                reply.printJsonFormat();
            else
                reply.isOk() ? ::printf("Cloud credential %d deleted.\n", id) : 
                               ::printf("Cloud credential could not be deleted. Error: %s\n",
                               STR(reply.errorString()));
            client.setExitStatus();
        }
        else 
            PRINT_ERROR("Unknown cloud-credentials operation.");
    } else if (options->isWatchlistsOperation())
    {
        if(options->isCreateWatchlist()) {
            success = client.createWatchlist(options);
            S9sRpcReply reply = client.reply();
            reply.isOk() ? ::printf("watchlist '%s' saved.\n", STR(options->watchlistName())) :
                           ::printf("Watchlist could not be saved. Error: %s.\n",
                           STR(reply.errorString()));
        }
        else if(options->isUpdateWatchlist()) {
            success = client.updateWatchlist(options);
            S9sRpcReply reply = client.reply();
            reply.isOk() ? ::printf("watchlist '%s' updated.\n", STR(options->watchlistName())) :
                           ::printf("Watchlist could not be updated. Error: %s.\n",
                           STR(reply.errorString()));
        }
        else if(options->isListWatchlists()) {
            success = client.listWatchlists(options);
            S9sRpcReply reply = client.reply();
            reply.printWatchlists();
        }
        else if(options->isDeleteWatchlist()) {
            const int id = options->watchlistId();
            success = client.deleteWatchlist(id);
            S9sRpcReply reply = client.reply();
            reply.isOk() ? ::printf("Watchlist %d deleted.\n", id) :
                           ::printf("Watchlist could not be deleted. Error: %s.\n",
                           STR(reply.errorString()));
        }
        else
            PRINT_ERROR("Unknown watchlists operation.");
    }
    else if (options->isPoolControllersOperation()) {
        if (options->isListControllers()) {
            client.listControllers(options);
            S9sRpcReply reply = client.reply();
            reply.printPoolControllers();
        }
        else if (options->isListDb()) {
            client.listDbClusterNodes(options);
            S9sRpcReply reply = client.reply();
            reply.printCmonDbClusterNodes();
        }
        else if (options->isListServicesBundles()) {
            // A transport error is in the reply too, so it is printed.
            client.getServicesBundles(options);
            S9sRpcReply reply = client.reply();
            reply.printServicesBundles();
        }
        else if (options->isAssignedController()) {
            client.assignedController(options);
            S9sRpcReply reply = client.reply();
            reply.printPoolControllers();
        }
        else if (options->isSetPoolModeRequested() || options->isUnsetPoolModeRequested()) {
            client.setPoolMode(options);
            S9sRpcReply reply = client.reply();
            if (options->isJsonRequested()) {
                reply.printJsonFormat();
                if (!reply.isOk())
                    options->setExitStatus(S9sOptions::Failed);
            } else {
                // check invalid request error on reply
                if (!reply.isOk()) {
                    // Also lists the missing prerequisites, if any.
                    reply.printSetPoolModeError();
                    reply.printConfigStorageMigration(stderr);
                    options->setExitStatus(S9sOptions::Failed);
                }
                else {
                    const S9sString mode = options->isSetPoolModeRequested() ? "set" : "unset";
                    ::printf("Pool mode %s successfully.\n", STR(mode));
                    reply.printConfigStorageMigration();
                }
            }
        }
        else if (options->isPoolReadiness())
        {
            success = client.getPoolModeReadiness(options);
            S9sRpcReply reply = client.reply();
            // With --print-json an error reply is printed as JSON too.
            if (options->isJsonRequested() || (success && reply.isOk()))
                reply.printPoolModeReadiness();
            else
                PRINT_ERROR("Failed to check pool mode readiness: %s",
                            STR(reply.errorString()));

            if (!success || !reply.isOk())
                options->setExitStatus(S9sOptions::Failed);
        }
        else if (options->isBootstrapDb())
        {
            success = client.bootstrapCmonDbCluster(options);
            S9sRpcReply reply = client.reply();
            maybeJobRegistered(client, clusterId, success);
        }
        else if (options->isAddController())
        {
            success = client.addNewController(options);
            S9sRpcReply reply = client.reply();
            maybeJobRegistered(client, clusterId, success);
        }
        else if (options->isAddDb())
        {
            success = client.addNewCmonDbInstance(options);
            S9sRpcReply reply = client.reply();
            maybeJobRegistered(client, clusterId, success);
        }
        else if (options->isDeleteDb())
        {
            success = client.deleteCmonDbInstance(options);
            S9sRpcReply reply = client.reply();
            maybeJobRegistered(client, clusterId, success);
        }
        else if (options->isAddServicesBundle())
        {
            success = client.addServicesBundle(options);
            S9sRpcReply reply = client.reply();
            maybeJobRegistered(client, clusterId, success);
        }
        else if (options->isDeleteServicesBundle())
        {
            success = client.deleteServicesBundle(options);
            S9sRpcReply reply = client.reply();
            maybeJobRegistered(client, clusterId, success);
        }
        else if (options->isStartController())
        {
            client.startController(options);
            S9sRpcReply reply = client.reply();
            if (!reply.isOk()) {
                PRINT_ERROR("Failed to start controller: %s", STR(reply.errorString()));
                options->setExitStatus(S9sOptions::Failed);
            }
            else {
                ::printf("Controller started successfully.\n");
            }
        }
        else if (options->isStopController())
        {
            client.stopController(options);
            S9sRpcReply reply = client.reply();
            if (!reply.isOk()) {
                PRINT_ERROR("Failed to stop controller: %s", STR(reply.errorString()));
                options->setExitStatus(S9sOptions::Failed);
            }
            else {
                ::printf("Controller stopped successfully.\n");
            }
        }
        else if (options->isRemoveController())
        {
            success = client.removeController(options);
            S9sRpcReply reply = client.reply();
            maybeJobRegistered(client, clusterId, success);
        }
        else if (options->isUpdateCmon())
        {
            success = client.updateCmon(options);
            S9sRpcReply reply = client.reply();
            maybeJobRegistered(client, clusterId, success);
        }
        else if (options->isListOpenBaoVersions())
        {
            success = client.listOpenBaoVersions(options);
            S9sRpcReply reply = client.reply();
            if (success && reply.isOk())
                reply.printOpenBaoVersionList();
            else
            {
                PRINT_ERROR("Failed to list OpenBao versions: %s",
                            STR(reply.errorString()));
                options->setExitStatus(S9sOptions::Failed);
            }
        }
        else if (options->isListConfigStorage())
        {
            success = client.listConfigStorage(options);
            S9sRpcReply reply = client.reply();
            if (success && reply.isOk())
                reply.printConfigStorageList();
            else
            {
                PRINT_ERROR("Failed to list configuration storage: %s",
                            STR(reply.errorString()));
                options->setExitStatus(S9sOptions::Failed);
            }
        }
        else if (options->isAddOpenBao())
        {
            success = client.installOpenBao(options);
            S9sRpcReply reply = client.reply();
            maybeJobRegistered(client, clusterId, success);
        }
        else if (options->isRemoveOpenBao())
        {
            success = client.removeOpenBao(options);
            S9sRpcReply reply = client.reply();
            maybeJobRegistered(client, clusterId, success);
        }
        else if (options->isStopOpenBao())
        {
            success = client.stopOpenBao(options);
            S9sRpcReply reply = client.reply();
            maybeJobRegistered(client, clusterId, success);
        }
        else if (options->isStartOpenBao())
        {
            success = client.startOpenBao(options);
            S9sRpcReply reply = client.reply();
            maybeJobRegistered(client, clusterId, success);
        }
        else if (options->isSetMaxClustersCapacityRequested())
        {
            client.setMaxClustersCapacity(options);
            S9sRpcReply reply = client.reply();
            if (!reply.isOk()) {
                PRINT_ERROR("Failed to set max clusters capacity: %s", STR(reply.errorString()));
                options->setExitStatus(S9sOptions::Failed);
            }
            else {
                ::printf("Max clusters capacity set to %d.\n", options->getMaxClustersCapacity());
            }
        }
        else
            PRINT_ERROR("Unknown controllers operation.");
    }
    else {
        PRINT_ERROR("Unknown operation.");
    }
}

/**
 * \param client A client for the communication.
 * \param jobId The ID of the job that we wait for.
 * \param client A client for the communication.
 *
 * This method waits for the given job to be finished (or failed, or aborted)
 * and will provide feedback in the form the user requested in the command 
 * line (printing job messages or a progress bar).
 */
void 
S9sBusinessLogic::waitForJob(
        const int       clusterId,
        const int       jobId, 
        S9sRpcClient   &client)
{
    S9sOptions  *options = S9sOptions::instance();
    
    if (options->isLogRequested() || options->isFollowRequested())
    {
        waitForJobWithLog(clusterId, jobId, client);
    } else {
        waitForJobWithProgress(clusterId, jobId, client);
    }
}

/**
 * \param client The client for the communication.
 * \param clusterId The ID of the cluster to drop.
 *
 * Creates the job that drops the cluster and follows it as the command line
 * options ask. With --uninstall a job removing the software from the nodes
 * runs first, see uninstallThenDropCluster().
 */
void
S9sBusinessLogic::executeDropCluster(S9sRpcClient &client, const int clusterId)
{
    S9sOptions *options = S9sOptions::instance();
    bool        success;

    if (options->uninstall())
    {
        uninstallThenDropCluster(client, clusterId);
        return;
    }

    success = client.dropCluster();
    maybeJobRegistered(client, clusterId, success);
}

/**
 * \returns The status of the job in \a reply if the reply is Ok and the job
 *   ended (FINISHED, FAILED or ABORTED), an empty string otherwise.
 */
static S9sString
jobEndStatusOf(const S9sRpcReply &reply)
{
    S9sVariantMap job;
    S9sString     status;

    if (!reply.isOk() || !reply.contains("job"))
        return S9sString();

    job    = reply.at("job").toVariantMap();
    status = job["status"].toString();
    if (status == "FINISHED" || status == "FAILED" || status == "ABORTED")
        return status;

    return S9sString();
}

/**
 * \param client The client for the communication.
 * \param clusterId The ID of the cluster to drop, given with --cluster-id.
 *
 * Runs "s9s cluster --drop --uninstall": creates the job removing the software
 * from the nodes of the cluster, waits for it to end even without --wait, and
 * creates the job dropping the cluster only if the first one FINISHED. Both
 * jobs are followed as the command line options ask; without --wait and
 * --log, batch mode prints only the ID of the drop job and --print-json only
 * the reply registering it, as with a plain --drop.
 *
 * Exit status: 1 if the first job did not finish or, with --wait or --log,
 * the drop job failed; the status the controller's refusal maps to (2, 3 or
 * 4) if a job was not created; 2, or the status of the failed request, if the
 * end of the first job or, with --wait or --log, of the drop job could not be
 * read. In none of these cases is the cluster dropped after a first job
 * that was not seen FINISHED. Options refused before any job is created
 * give 6.
 */
void
S9sBusinessLogic::uninstallThenDropCluster(
        S9sRpcClient &client, const int clusterId)
{
    S9sOptions *options = S9sOptions::instance();
    bool follow     = options->isWaitRequested() || options->isLogRequested();
    int  exitStatus = options->exitStatus();
    S9sRpcReply created;
    S9sString   status;
    int         jobId;
    bool        success;

    // The drop job takes its cluster only from an explicit --cluster-id,
    // the uninstall job also from --cluster-name or the default cluster
    // of the configuration: anything else could delete the software of
    // one cluster and then fail to drop it, or drop another one.
    if (!options->hasClusterIdOption() || options->hasClusterNameOption())
    {
        PRINT_ERROR(
                "The --drop --uninstall options need the --cluster-id "
                "option and do not take --cluster-name.");

        options->setExitStatus(S9sOptions::BadOptions);
        return;
    }

    // A scheduled or repeating uninstall job ends after this program has
    // stopped waiting for it, so no drop job would follow it.
    if (!options->schedule().empty() || !options->recurrence().empty())
    {
        PRINT_ERROR(
                "The --drop --uninstall options can not be used with "
                "--schedule or --recurrence.");

        options->setExitStatus(S9sOptions::BadOptions);
        return;
    }

    // The uninstall job has no dry run: it would delete the software while
    // the drop job only pretends to drop the cluster.
    if (options->dry())
    {
        PRINT_ERROR(
                "The --drop --uninstall options can not be used with "
                "--dry.");

        options->setExitStatus(S9sOptions::BadOptions);
        return;
    }

    success = client.uninstallClusterSoftware();
    created = client.reply();
    jobId   = created.jobId();

    if (!success || !created.isOk() || jobId <= 0)
    {
        // Prints the error and sets the exit status the refusal maps to.
        if (!success || !created.isOk())
            maybeJobRegistered(client, clusterId, success);
        else
            PRINT_ERROR("The controller did not return the ID of the job.");

        if (options->exitStatus() == S9sOptions::ExitOk)
            options->setExitStatus(S9sOptions::Failed);

        PRINT_ERROR("Cluster %d was not dropped.", clusterId);
        return;
    }

    // The status the waiter saw last is the end of the job; it is not
    // read again, as a lookup failing now would hide an end already seen.
    if (follow)
    {
        waitForJob(clusterId, jobId, client);
        status = jobEndStatusOf(client.reply());
    }
    else if (!options->isBatchRequested() && !options->isJsonRequested())
    {
        // Batch and JSON output carry only the drop job, as a script reads
        // one ID or one document; the errors below name this job.
        created.printJobStarted();
        printf("Waiting for job %d to end; cluster %d is dropped only if it "
               "finishes.\n",
               jobId,
               clusterId);

        fflush(stdout);
    }

    if (status.empty())
        status = jobEndStatus(jobId, client);

    if (status.empty())
    {
        PRINT_ERROR(
                "Could not read the state of job %d removing the software "
                "from cluster %d; the cluster was not dropped.",
                jobId,
                clusterId);

        if (options->exitStatus() == S9sOptions::ExitOk)
            options->setExitStatus(S9sOptions::Failed);

        return;
    }

    if (status != "FINISHED")
    {
        PRINT_ERROR(
                "The software was not removed from all nodes of cluster "
                "%d; the cluster was not dropped. See job %d.",
                clusterId,
                jobId);

        // The most common first run: the controller lists the data it would
        // delete and fails the job, changing nothing, until --force is given.
        if (status == "FAILED" && !options->force())
        {
            PRINT_ERROR(
                    "Without --force the controller deletes no data; if job "
                    "%d lists the data to delete, run the command again with "
                    "--force to delete it.",
                    jobId);
        }

        options->setExitStatus(S9sOptions::JobFailed);
        return;
    }

    // A request that failed before the job was seen FINISHED, and was
    // retried, does not fail the command.
    options->setExitStatus(static_cast<S9sOptions::ExitCodes>(exitStatus));

    success = client.dropCluster();
    created = client.reply();

    if (!success || !created.isOk() || created.jobId() <= 0)
    {
        // Prints the error and sets the exit status the refusal maps to.
        if (!success || !created.isOk())
            maybeJobRegistered(client, clusterId, success);
        else
            PRINT_ERROR("The controller did not return the ID of the job.");

        if (options->exitStatus() == S9sOptions::ExitOk)
            options->setExitStatus(S9sOptions::Failed);

        PRINT_ERROR(
                "The software was removed from the nodes of cluster %d, but "
                "the cluster was not dropped. Run 's9s cluster --drop "
                "--cluster-id=%d' to drop it.",
                clusterId,
                clusterId);

        return;
    }

    if (follow)
    {
        waitForJob(clusterId, created.jobId(), client);
        status = jobEndStatusOf(client.reply());
        if (status == "FINISHED")
        {
            // As for the first job: a failed request the wait retried does
            // not fail the command once the job is seen FINISHED.
            options->setExitStatus(
                    static_cast<S9sOptions::ExitCodes>(exitStatus));
        }
        else if (status == "FAILED" || status == "ABORTED")
        {
            options->setExitStatus(S9sOptions::JobFailed);
        }
        else if (status.empty())
        {
            // The waiter gave up: whether the cluster was dropped is not
            // known, which must not read as success.
            PRINT_ERROR(
                    "Could not read how job %d dropping cluster %d ended; "
                    "see 's9s job --log --job-id=%d'.",
                    created.jobId(),
                    clusterId,
                    created.jobId());

            if (options->exitStatus() == S9sOptions::ExitOk)
                options->setExitStatus(S9sOptions::Failed);
        }
    }
    else
    {
        created.printJobStarted();
    }
}

/**
 * \param jobId The ID of the job to wait for.
 * \param client The client for the communication.
 * \returns The status the job ended in (FINISHED, FAILED or ABORTED), or an
 *   empty string if its state could not be read.
 *
 * Waits for the job to end without printing anything. A reply without the
 * job's status counts as a failed request, and the wait gives up after the
 * fourth failed request in a row.
 */
S9sString
S9sBusinessLogic::jobEndStatus(const int jobId, S9sRpcClient &client)
{
    S9sRpcReply   reply;
    S9sVariantMap job;
    S9sString     status;
    bool          success;
    int           nFailures = 0;

    for (;;)
    {
        success = client.getJobInstanceForWait(jobId) && client.reply().isOk();
        if (success)
        {
            reply = client.reply();
            if (!jobEndStatusOf(reply).empty())
                return jobEndStatusOf(reply);

            job    = reply["job"].toVariantMap();
            status = job["status"].toString();
        }
        else if (client.reply().isAuthRequired() && !client.authenticate())
        {
            return S9sString();
        }

        if (success && !status.empty())
            nFailures = 0;
        else if (++nFailures > 3)
            return S9sString();

        sleep(1);
    }
}

void
S9sBusinessLogic::executeClusterPing(
        S9sRpcClient &client)
{
    S9sOptions  *options = S9sOptions::instance();
    bool         continuous = options->isWaitRequested();
    S9sRpcReply  reply;
    bool         success;
    int          sequenceIndex = 0;

again:
    success = client.pingCluster();
    
    options->setExitStatus(S9sOptions::ExitOk);
    client.setExitStatus();

    if (success)
    {
        reply = client.reply();

        success = reply.isOk();    
        reply.printClusterPing(sequenceIndex);
    } else {
        if (options->isJsonRequested())
            reply.printJsonFormat();
        else
            PRINT_ERROR("%s", STR(client.errorString()));
            
        options->setExitStatus(S9sOptions::Failed);
    }

    if (continuous)
    {
        usleep(1000000);
        goto again;
    }
}

void
S9sBusinessLogic::executeControllerPing(
        S9sRpcClient &client)
{
    S9sOptions  *options = S9sOptions::instance();
    bool         continuous = options->isWaitRequested();
    S9sRpcReply  reply;
    bool         success;
    int          sequenceIndex = 0;

again:
    success = client.pingController();
    
    options->setExitStatus(S9sOptions::ExitOk);
    client.setExitStatus();

    if (success)
    {
        reply = client.reply();

        success = reply.isOk();    
        reply.printControllerPing(sequenceIndex);
    } else {
        if (options->isJsonRequested())
            reply.printJsonFormat();
        else
            PRINT_ERROR("%s", STR(client.errorString()));
            
        options->setExitStatus(S9sOptions::Failed);
    }

    if (continuous)
    {
        usleep(1000000);
        goto again;
    }
}

/**
 * \param client A client for the communication.
 *
 * Execute the "script --tree" operation.
 */
void
S9sBusinessLogic::executeScriptTree(
        S9sRpcClient &client)
{
    S9sOptions  *options = S9sOptions::instance();
    S9sRpcReply reply;
    bool        success;

    success = client.treeScripts();
    if (success)
    {
        reply = client.reply();
        reply.printScriptTree();
    } else {
        if (options->isJsonRequested())
            reply.printJsonFormat();
        else
            PRINT_ERROR("%s", STR(client.errorString()));
    }
}

/**
 * \param client A client for the communication.
 *
 * Execute the "cluster --list" operation.
 */
void
S9sBusinessLogic::executeClusterList(
        S9sRpcClient &client)
{
    S9sOptions  *options = S9sOptions::instance();
    S9sRpcReply reply;
    bool        success;

    success = client.getClusters();
    if (success)
    {
        reply = client.reply();
        reply.printClusterList();
    } else {
        if (options->isJsonRequested())
            reply.printJsonFormat();
        else
            PRINT_ERROR("%s", STR(client.errorString()));
    }
}

/**
 *
 */
void 
S9sBusinessLogic::executeNodeGraph(
        S9sRpcClient &client)
{
    S9sOptions  *options   = S9sOptions::instance();
    int          clusterId = options->clusterId();
    S9sString    graphName = options->graph().toLower();
    S9sCmonGraph::GraphTemplate graphTemplate;
    S9sRpcReply  reply;
    bool         success;

    graphTemplate = S9sCmonGraph::stringToGraphTemplate(graphName);
    if (graphTemplate == S9sCmonGraph::Unknown)
    {
        PRINT_ERROR("Graph type '%s' is invalid.", STR(graphName));
        return;
    }

    success = client.getStats(clusterId, S9sCmonGraph::statName(graphTemplate));
    client.setExitStatus();

    if (success)
    {
        reply = client.reply();
        success = reply.isOk();
        if (success)
        {
            reply.printGraph();
        } else {
            if (options->isJsonRequested())
                reply.printJsonFormat();
            else
                PRINT_ERROR("%s", STR(reply.errorString()));
        }
    } else {
        PRINT_ERROR("%s", STR(client.errorString()));
    }
}
 
/**
 * \param client A client for the communication.
 * 
 * Executing the node --list and node --stat if no graph is requested.
 */
void 
S9sBusinessLogic::executeNodeList(
        S9sRpcClient &client)
{
    S9sOptions  *options = S9sOptions::instance();
    S9sRpcReply reply;
    bool        success;

    success = client.getClusters();
    client.setExitStatus();

    if (success)
    {
        reply = client.reply();

        success = reply.isOk();
        if (success)
        {
            reply.printNodeList();
        } else {
            if (options->isJsonRequested())
                reply.printJsonFormat();
            else
                PRINT_ERROR("%s", STR(reply.errorString()));
        }
    } else {
        PRINT_ERROR("%s", STR(client.errorString()));
    }
}

/**
 * \param client A client for the communication.
 *
 */
void 
S9sBusinessLogic::executeConfigList(
        S9sRpcClient &client)
{
    S9sOptions  *options = S9sOptions::instance();
    S9sRpcReply reply;
    bool        success;

    success = client.getConfig(options->nodes());
    client.setExitStatus();            
    
    if (success)
    {
        reply = client.reply();

        success = reply.isOk();
        if (success)
        {
            reply.printConfigList();
        } else {
            if (options->isJsonRequested())
                reply.printJsonFormat();
            else
                PRINT_ERROR("%s", STR(reply.errorString()));
        }
    } else {
        PRINT_ERROR("%s", STR(client.errorString()));
    }
}

/**
 * \param client A client for the communication.
 *
 */
void 
S9sBusinessLogic::executePullConfig(
        S9sRpcClient &client)
{
    S9sOptions  *options   = S9sOptions::instance();
    S9sString    outputDir = options->outputDir();
    S9sRpcReply  reply;
    S9sDir       dir;
    bool         success;

    /*
     * 
     */
    if (outputDir.empty())
    {
        PRINT_ERROR(
                "The output driectory is not set.\n"
                "Use the --output-dir command line option to set it.");
        return;
    }

    dir = S9sDir(outputDir);
    if (!dir.exists())
    {
        success = dir.mkdir();
        if (!success)
        {
            PRINT_ERROR("%s", STR(dir.errorString()));
            return;
        }
    }
    
    if (!dir.exists())
    {
        PRINT_ERROR("Unable to create directory '%s'.", STR(outputDir));
        return;
    }

    /*
     *
     */
    success = client.getConfig(options->nodes());
    if (!success)
    {
        PRINT_ERROR("%s", STR(client.errorString()));
        return;
    }

    reply   = client.reply();
    success = reply.isOk();
    if (!success)
    {
        if (options->isJsonRequested())
            reply.printJsonFormat();
        else
            PRINT_ERROR("%s", STR(reply.errorString()));

        return;
    }

    reply.saveConfig(outputDir);
}

void 
S9sBusinessLogic::executeMaintenanceList(
        S9sRpcClient &client)
{
    S9sOptions  *options = S9sOptions::instance();
    S9sRpcReply reply;
    bool        success;

    success = client.getMaintenance();
    if (success)
    {
        reply = client.reply();
        success = reply.isOk();
        if (success)
        {
            if (options->isJsonRequested())
                reply.printJsonFormat();
            else
                reply.printMaintenanceList();
        } else {
            if (options->isJsonRequested())
                reply.printJsonFormat();
            else
                PRINT_ERROR("%s", STR(reply.errorString()));
        }
    } else {
        PRINT_ERROR("%s", STR(client.errorString()));
    }
}

void 
S9sBusinessLogic::executeMetaTypeList(
        S9sRpcClient &client)
{
    S9sOptions  *options = S9sOptions::instance();
    S9sRpcReply reply;
    bool        success;

    success = client.getMetaTypes();
    if (success)
    {
        reply = client.reply();
        success = reply.isOk();
        if (success)
        {
            if (options->isJsonRequested())
                reply.printJsonFormat();
            else
                reply.printMetaTypeList();
        } else {
            if (options->isJsonRequested())
                reply.printJsonFormat();
            else
                PRINT_ERROR("%s", STR(reply.errorString()));
        }
    } else {
        PRINT_ERROR("%s", STR(client.errorString()));
    }
}

void 
S9sBusinessLogic::executeMetaTypePropertyList(
        S9sRpcClient &client)
{
    S9sOptions  *options  = S9sOptions::instance();
    S9sString    typeName = options->type();
    S9sRpcReply reply;
    bool        success;

    success = client.getMetaTypeProperties(typeName);
    if (success)
    {
        reply = client.reply();
        success = reply.isOk();
        if (success)
        {
            if (options->isJsonRequested())
                reply.printJsonFormat();
            else
                reply.printMetaTypePropertyList();
        } else {
            if (options->isJsonRequested())
                reply.printJsonFormat();
            else
                PRINT_ERROR("%s", STR(reply.errorString()));
        }
    } else {
        PRINT_ERROR("%s", STR(client.errorString()));
    }
}

/**
 * \param client A client for the communication.
 */
void 
S9sBusinessLogic::executeExecute(
        S9sRpcClient &client)
{
    S9sOptions  *options    = S9sOptions::instance();
    uint         nFileNames = options->nExtraArguments();
    S9sString    content;
    S9sString    fileName  = "stdin";
    S9sString    arguments = "";
    S9sString    errorString;
    S9sRpcReply  reply;
    bool         success;
 
    if (nFileNames == 0u)
    {
        content = S9sString::readStdIn();
        success = client.executeExternalScript(fileName, content, arguments);

        if (success)
        {
            reply = client.reply();
            reply.printScriptOutput();
        }
    } else if (nFileNames > 1u)
    {
        PRINT_ERROR("Multiple file names in the command line.");
    } else {
        fileName = options->extraArgument(0u);
        
        success = S9sString::readFile(fileName, content, errorString);
        if (!success)
        {
            PRINT_ERROR("%s\n", STR(errorString));
            return;
        }

        success = client.executeExternalScript(fileName, content, arguments);
        if (success)
        {
            reply = client.reply();
            reply.printScriptOutput();
        }
    }
}

void 
S9sBusinessLogic::executeSystemCommand(
        S9sRpcClient &client)
{
    S9sOptions  *options    = S9sOptions::instance();
    uint         nFileNames = options->nExtraArguments();
    S9sString    content;
    S9sString    fileName  = "stdin";
    S9sString    arguments = "";
    S9sString    errorString;
    S9sRpcReply  reply;
    bool         success;
 
    if (!options->shellCommand().empty() && nFileNames > 1u)
    {
        PRINT_ERROR(
                "The --shell-command and the filename are mutually"
                "exclusive. Provide one or the other.");

    } else if (!options->shellCommand().empty())
    {
        success = client.executeSystemCommand(options->shellCommand());
        maybeJobRegistered(client, options->clusterId(), success);
    } else if (nFileNames == 0u)
    {
        content = S9sString::readStdIn();
        S9sVariantList lines = content.split("\n");
        S9sString      line;

        if (lines.empty())
        {
            PRINT_ERROR("No lines.");
            return;
        }

        success = client.executeSystemCommand(lines);
        maybeJobRegistered(client, options->clusterId(), success);
    } else if (nFileNames > 1u)
    {
        PRINT_ERROR("Multiple file names in the command line.");
    } else {
        S9sVariantList lines;
        S9sString      line;
        S9sFile        file(options->extraArgument(0u));
       
        if (!file.openForRead())
        {
            PRINT_ERROR("%s", STR(file.errorString()));
            return;
        }

        while (file.readLine(line))
        {
            lines << line.trim("\r\n");
        }

        if (lines.empty())
        {
            PRINT_ERROR("File is empty.");
            return;
        }

        success = client.executeSystemCommand(lines);
        maybeJobRegistered(client, options->clusterId(), success);
    }
}

/**
 * \param client A client for the communication.
 */
void 
S9sBusinessLogic::executeNodeSet(
        S9sRpcClient &client)
{
    bool            success;

    success = client.setHost();
    client.printMessages("Ok.", success);
    client.setExitStatus();
}

/**
 * This method provides a continuous display of one specific cluster that is
 * similar to the "top" utility.
 */
void 
S9sBusinessLogic::executeTop(
        S9sRpcClient       &client,
        S9sTopUi::ViewMode  mode)
{
    S9sTopUi ui(client, mode);

    ui.start();
    sleep(1);

    ui.executeTop();
}

/**
 * \param client A client for the communication.
 *
 * Executes the --list operation on the processes thus providing a list of
 * running processes.
 */
void 
S9sBusinessLogic::executeProcessList(
        S9sRpcClient &client)
{
    S9sRpcReply reply;
    bool        success;

    success = client.getRunningProcesses();
    if (success)
    {
        reply = client.reply();
        reply.printProcessList();
    } else {
        PRINT_ERROR("%s", STR(client.errorString()));
    }
}

void 
S9sBusinessLogic::executePrintKeys(
        S9sRpcClient &client)
{
    S9S_DEBUG("");
    S9sRpcReply reply;
    bool        success;

    success = client.getKeys();
    if (success)
    {
        reply = client.reply();
        reply.printKeys();
    } else {
        PRINT_ERROR("%s", STR(client.errorString()));
    }
}

void 
S9sBusinessLogic::printBackupSchedules(
        S9sRpcClient &client)
{
    S9sOptions  *options = S9sOptions::instance();
    int         clusterId = options->clusterId();
    S9sRpcReply reply;
    bool        success;

    success = client.getBackupSchedules(clusterId);
    if (success)
    {
        reply = client.reply();
        reply.printBackupSchedules();
    } else {
        PRINT_ERROR("%s", STR(client.errorString()));
    }
}

void 
S9sBusinessLogic::printSnapshotRepositories(
        S9sRpcClient &client)
{
    S9sOptions  *options = S9sOptions::instance();
    int         clusterId = options->clusterId();
    S9sRpcReply reply;
    bool        success;
    bool        allClusters = clusterId <= 0;

    success = client.getSnapshotRepositories(clusterId);
    if (success)
    {
        reply = client.reply();
        reply.printSnapshotRepositories(allClusters);
    } else {
        PRINT_ERROR("%s", STR(client.errorString()));
    }
}

void
S9sBusinessLogic::printPgBackRestRepositories(
        S9sRpcClient &client)
{
    S9sOptions  *options = S9sOptions::instance();
    int         clusterId = options->clusterId();
    S9sRpcReply reply;
    bool        success;

    success = client.getPgBackRestRepositories(clusterId);
    if (success)
    {
        reply = client.reply();
        reply.printPgBackRestRepositories();
    } else {
        PRINT_ERROR("%s", STR(client.errorString()));
    }
}

bool
S9sBusinessLogic::deleteSnapshotRepository(
        S9sRpcClient &client)
{
    S9sRpcReply reply;
    bool        success;

    success = client.deleteSnapshotRepository();
    if (success)
    {
        reply = client.reply();
    } else {
        PRINT_ERROR("%s", STR(client.errorString()));
    }
    return success;
}

void 
S9sBusinessLogic::executeBackupList(
        S9sRpcClient &client)
{
    S9sOptions  *options = S9sOptions::instance();
    int         clusterId = options->clusterId();
    S9sRpcReply reply;
    bool        success;

    success = client.getBackups(clusterId);
    if (success)
    {
        reply = client.reply();
        reply.printBackupList();
    } else {
        PRINT_ERROR("%s", STR(client.errorString()));
    }
}

void
S9sBusinessLogic::executeBinlogBackupList(
        S9sRpcClient &client)
{
    S9sOptions  *options = S9sOptions::instance();
    int         clusterId = options->clusterId();
    S9sRpcReply reply;
    bool        success;

    success = client.getBinlogBackups(clusterId);
    if (success)
    {
        reply = client.reply();
        reply.printBinlogBackupList();
    } else {
        PRINT_ERROR("%s", STR(client.errorString()));
    }
}

/**
 * This function will execute the listing of the users that can be requested by
 * the --list and --whoami command line options.
 */
void
S9sBusinessLogic::executeUserList(
        S9sRpcClient &client)
{
    S9sRpcReply reply;
    bool        success;

    success = client.getUsers();
    if (success)
    {
        reply = client.reply();
        reply.printUserList();
    } else {
        PRINT_ERROR("%s", STR(client.errorString()));
    }
}

void 
S9sBusinessLogic::executeAccountList(
        S9sRpcClient &client)
{
    S9sRpcReply reply;
    bool        success;

    // to determine the cluster type
    S9sString   clusterType;
    success = client.getClusters();
    reply   = client.reply();
    S9sVariantList clusterList = reply.clusters();
    if (clusterList.size() > 0)
        clusterType = clusterList[0]["cluster_type"].toString();

    success = client.getAccounts();
    if (success)
    {
        reply = client.reply();
        reply.printAccountList(clusterType);
    } else {
        PRINT_ERROR("%s", STR(client.errorString()));
    }
}


// FIXME: We should not need a method for this.
void 
S9sBusinessLogic::executeGroupList(
        S9sRpcClient &client)
{
    S9sRpcReply reply;
    bool        success;

    success = client.getGroups();
    if (success)
    {
        reply = client.reply();
        reply.printGroupList();
    } else {
        PRINT_ERROR("%s", STR(client.errorString()));
    }
}

/**
 * \param client A client for the communication.
 *
 * Executes the --list operation on the jobs thus providing a list of jobs.
 */
void 
S9sBusinessLogic::executeJobList(
        S9sRpcClient &client)
{
    S9sOptions  *options     = S9sOptions::instance();
    int          clusterId   = options->clusterId();
    S9sString    clusterName = options->clusterName();
    S9sRpcReply  reply;
    bool         success;

    if (options->hasJobId())
        success = client.getJobInstance(options->jobId());
    else
        success = client.getJobInstances(clusterName, clusterId);

    if (success)
    {
        reply = client.reply();
        success = reply.isOk();
        if (success)
        {
            reply.printJobList();
        } else {
            if (options->isJsonRequested())
                reply.printJsonFormat();
            else
                PRINT_ERROR("%s", STR(reply.errorString()));
        }
    } else {
        PRINT_ERROR("%s", STR(client.errorString()));
    }
}

/**
 * \param client A client for the communication.
 *
 * Executes the --stuck operation on the jobs, listing the jobs currently
 * running longer than their command class's configured stuck-job
 * threshold.
 */
void
S9sBusinessLogic::executeJobStuckList(
        S9sRpcClient &client)
{
    S9sOptions  *options     = S9sOptions::instance();
    int          clusterId   = options->clusterId();
    S9sString    clusterName = options->clusterName();
    S9sRpcReply  reply;
    bool         success;

    success = client.getStuckJobs(clusterName, clusterId);

    if (success)
    {
        reply = client.reply();
        success = reply.isOk();
        if (success)
        {
            reply.printStuckJobList();
        } else {
            if (options->isJsonRequested())
                reply.printJsonFormat();
            else
                PRINT_ERROR("%s", STR(reply.errorString()));
        }
    } else {
        PRINT_ERROR("%s", STR(client.errorString()));
    }
}

void
S9sBusinessLogic::executeLogList(
        S9sRpcClient &client)
{
    S9sOptions  *options = S9sOptions::instance();
    S9sRpcReply reply;
    bool        success;

    success = client.getLog();
    client.setExitStatus();

    if (success)
    {
        reply = client.reply();
        success = reply.isOk();
        
        if (success)
        {
            reply.printLogList();
        } else {
            if (options->isJsonRequested())
                reply.printJsonFormat();
            else
                PRINT_ERROR("%s", STR(reply.errorString()));
        }
    } else {
        PRINT_ERROR("%s", STR(client.errorString()));
    } 
}

/**
 * \param client A client for the communication.
 * 
 * This method will get the job messages from the controller and print them to
 * the standard output.
 */
void 
S9sBusinessLogic::executeJobLog(
        S9sRpcClient &client)
{
    S9sOptions  *options = S9sOptions::instance();
    S9sRpcReply reply;
    int         jobId     = options->jobId();
    bool        success;

    success = client.getJobLog(jobId, options->limit(), options->offset());
    if (success)
    {
        reply = client.reply();
        
        success = reply.isOk();
        if (success)
        {
            reply.printJobLog();
        } else {
            if (options->isJsonRequested())
                reply.printJsonFormat();
            else
                PRINT_ERROR("%s", STR(reply.errorString()));
        }

    } else {
        PRINT_ERROR("%s", STR(client.errorString()));
    }
}

/**
 * This method should be called when we sent a request that supposed to create a
 * new job. If a new job is indeed created this will take care of monitoring the
 * job, if not, the error will be also handled here.
 */
void
S9sBusinessLogic::maybeJobRegistered(
        S9sRpcClient &client,
        const int     clusterId,
        bool          success)
{
    S9sOptions    *options = S9sOptions::instance();
    S9sRpcReply    reply;

    //S9S_WARNING("success: %s", success ? "true" : "false");
    client.setExitStatus();

    if (success/* && client.reply().requestStatus() == S9sRpcReply::Ok*/)
    {
        jobRegistered(client, clusterId);
    } else {
        reply = client.reply();
        if (options->isJsonRequested())
        {
            reply.printJsonFormat();
        } else {
            PRINT_ERROR("%s", STR(client.errorString()));
        }
    
        client.setExitStatus();
    }
}


/**
 * \param client The client that just created the new job with the reply in it.
 * \param clusterId The ID of the cluster that executes the job.
 *
 * This method can be called when a new job is registered using the RPC client.
 * This function will print the necessary messages to inform the user about the
 * new job, wait for the job to ended if necessary, show the progress or the job
 * messages if the command line options or settings suggests that should be
 * done.
 */
void
S9sBusinessLogic::jobRegistered(
        S9sRpcClient &client,
        const int     clusterId)
{
    S9sOptions    *options = S9sOptions::instance();
    S9sRpcReply    reply;
    bool           success;

    reply = client.reply();
    success = reply.isOk();
    
    if (success)
    {
        if (options->isWaitRequested() || options->isLogRequested())
        {
            waitForJob(clusterId, reply.jobId(), client);
            maybePrintAllocatedClusterId(reply.jobId(), client);
        } else {
            reply.printJobStarted();
        }
    } else {
        if (options->isJsonRequested())
            reply.printJsonFormat();
        else
            PRINT_ERROR("%s", STR(reply.errorString()));
    }
}

/**
 * \param jobId The ID of the job to monitor with a progress bar.
 * \param client The client for the communication.
 *
 * This method can be used to wait until a job is finished and print a progress
 * report in the meantime.
 */
void 
S9sBusinessLogic::waitForJobWithProgress(
        const int     clusterId,
        const int     jobId, 
        S9sRpcClient &client)
{
    S9sOptions    *options         = S9sOptions::instance();
    bool           syntaxHighlight = options->useSyntaxHighlight();
    bool           isTerminal      = options->isTerminal();
    const char    *rotate[]        = { "/", "-", "\\", "|" };
    int            rotateCycle     = 0;
    S9sRpcReply    reply;
    bool           success, finished;
    S9sString      progressLine, previousProgressLine;
    bool           titlePrinted = false;
    int            nFailures = 0;
    int            nAuthentications = 0;

    if (syntaxHighlight)
        printf("\033[?25l"); 

    for (;;)
    {
        /*
         * Getting the job instance from the controller.
         */
        success = client.getJobInstanceForWait(jobId);
        if (success)
        {
            reply     = client.reply();
            success   = reply.isOk();

            if (reply.isAuthRequired())
            {
                if (nAuthentications > 3)
                    break;

                success = client.authenticate();
                ++nAuthentications;
            } else {
                nAuthentications = 0;
            }
        }
        
        if (success)
        {
            nFailures = 0;
        } else {
            PRINT_ERROR("%s", STR(reply.errorString()));
            reply.printJsonFormat();
            ++nFailures;
            if (nFailures > 3)
                break;

            continue;
        }

        nFailures = 0;

        if (options->isJsonRequested())
        {
            reply     = client.reply();
            reply.printJsonFormat();
        
            fflush(stdout); 
            finished = reply.progressLine(progressLine, syntaxHighlight);

            if (finished)
                break;

            sleep(1);
        }
        
        /*
         * Printing the title if it is not yet printed.
         */
        if (!titlePrinted && !reply.jobTitle().empty())
        {
            const char *titleBegin = "";
            const char *titleEnd   = "";

            if (syntaxHighlight)
            {
                titleBegin = TERM_BOLD;
                titleEnd   = TERM_NORMAL;
            }

            printf("%s%s%s\n", 
                    titleBegin,
                    STR(reply.jobTitle()),
                    titleEnd);

            titlePrinted = true;
        }

        /*
         * Printing the progress line.
         */
        finished = reply.progressLine(progressLine, syntaxHighlight);
        if (progressLine.empty())
            goto end_of_loop;
        
        if (!isTerminal && progressLine == previousProgressLine)
            goto end_of_loop;
        
        // This helps debug the progress values the controller send us.
        if (options->isDebug() && 
                !previousProgressLine.empty() &&
                progressLine != previousProgressLine)
        {
            printf("\n");
        }

        printf("%s %s\033[K\r", rotate[rotateCycle], STR(progressLine));

        previousProgressLine = progressLine;

        if (reply.isJobFailed())
            options->setExitStatus(S9sOptions::JobFailed);

        fflush(stdout);
        sleep(1);

        ++rotateCycle;
        rotateCycle %= sizeof(rotate) / sizeof(void *);

end_of_loop:
        if (finished)
            break;
    }

    if (syntaxHighlight)
        printf("\033[?25h");

    printf("\n");
}

/**
 * \param clusterId The ID of the cluster that executes the job.
 * \param jobId The ID of the job to monitor.
 * \param client The client for the communication.
 *
 * This function will wait for the job to be finished and will continuously
 * print the job messages.
 */
void 
S9sBusinessLogic::waitForJobWithLog(
        const int     clusterId,
        const int     jobId, 
        S9sRpcClient &client)
{
    S9sOptions    *options         = S9sOptions::instance();
    S9sVariantMap  job;
    S9sRpcReply    reply;
    bool           success, finished;
    int            nLogsPrinted = 0;
    int            nEntries;
    int            nFailures = 0;
    int            nAuthentications = 0;

    for (;;)
    {
        /*
         * Requested at most 300 log messages. If we have more we will print
         * them later in the next round.
         */
        success = client.getJobLog(jobId, 300, nLogsPrinted, false);
        if (success)
        {
            reply     = client.reply();
            success   = reply.isOk();

            if (reply.isAuthRequired())
            {
                if (nAuthentications > 3)
                    break;

                success = client.authenticate();
                ++nAuthentications;
            } else {
                nAuthentications = 0;
            }
        }

        /*
         * If we have errors we count them, if we have more errors than we care
         * to abide we exit.
         */
        if (success)
        { 
            nFailures = 0;
        } else {
            bool messagePrinted = false;

            if (!reply.errorString().empty())
            {
                PRINT_ERROR("%s", STR(reply.errorString()));
                messagePrinted = true;
            }

            if (!client.errorString().empty())
            {
                PRINT_ERROR("%s", STR(client.errorString()));
                messagePrinted = true;
            }

            if (!messagePrinted)
            {
                PRINT_ERROR("Error while getting job log.");
            }

            ++nFailures;
            if (nFailures > 3)
                break;

            continue;
        }

        /*
         * Printing the log messages.
         */
        nEntries = reply["messages"].toVariantList().size();
        if (nEntries > 0)
            reply.printJobLog();

        nLogsPrinted += nEntries;

        job = reply["job"].toVariantMap();
        if (job["status"] == "FAILED" || job["status"] == "ABORTED")
        {
            options->setExitStatus(S9sOptions::JobFailed);
        }

        finished = 
            job["status"] == "ABORTED"   ||
            job["status"] == "FINISHED"  ||
            job["status"] == "FAILED";
        
        fflush(stdout);
        if (finished)
            break;
        
        sleep(1);
    }

    printf("\n");
}

/**
 * \param jobId The ID of the job that just ended.
 * \param client The client for the communication.
 *
 * Jobs creating a new cluster (e.g. create_cluster) report the ID of the
 * cluster they allocated in the "allocated_cluster_id" property of the job.
 * This method prints it once the job ended, so the user learns the ID of the
 * new cluster, even when another controller of the pool created it. Nothing
 * is printed for other jobs or when the job released the ID (failed).
 */
void
S9sBusinessLogic::maybePrintAllocatedClusterId(
        const int     jobId,
        S9sRpcClient &client)
{
    S9sOptions    *options = S9sOptions::instance();
    S9sRpcReply    reply;
    S9sVariantMap  job;
    int            allocatedClusterId;

    if (options->isJsonRequested() || !client.getJobInstanceForWait(jobId))
        return;

    reply = client.reply();
    if (!reply.isOk())
        return;

    job = reply["job"].toVariantMap();
    if (!job.contains("allocated_cluster_id"))
        return;

    allocatedClusterId = job["allocated_cluster_id"].toInt();
    if (allocatedClusterId > 0)
        printf("Created cluster with ID %d.\n", allocatedClusterId);
}

/**
 * \param privateKeyPath The path of the private key file.
 * \param publicKey The string where the method returns the public key.
 * \returns True if the keys exists or created.
 *
 */
bool
S9sBusinessLogic::ensureHasAuthKey(
        const S9sString &privateKeyPath,
        S9sString       &publicKey)
{
    S9sOptions    *options  = S9sOptions::instance();
    S9sRsaKey      rsaKey;
    S9sString      errorString;
    S9sString      publicKeyPath;

    if (privateKeyPath.empty())
    {
        PRINT_ERROR("The private key path is empty!");
        return false;
    }

    if (options->isGenerateKeyRequested())
    {
        // check if key exists and is valid, otherwise generate a new key-pair
        S9sRsaKey key;

        if (key.loadKeyFromFile(privateKeyPath) && key.isValid())
        {
            PRINT_VERBOSE(
                    "Keyfile '%s' exists and valid.", 
                    STR(privateKeyPath));
        } else {
            PRINT_VERBOSE(
                    "Generating an RSA key-pair (%s).", 
                    STR(privateKeyPath));

            publicKeyPath = privateKeyPath;
            publicKeyPath.replace(".key", "");
            publicKeyPath += ".pub";

            if (!key.generateKeyPair() ||
                !key.saveKeys(privateKeyPath, publicKeyPath, errorString))
            {
                if (errorString.empty())
                    errorString = "RSA key generation failure.";

                PRINT_ERROR("Key generation failed: %s", STR(errorString));
            }
        }
    }

    if (!rsaKey.loadKeyFromFile(privateKeyPath) || !rsaKey.isValid())
    {
        if (options->isGenerateKeyRequested())
        {
            PRINT_ERROR(
                    "User keyfile couldn't be loaded: %s", 
                    STR(privateKeyPath));
        }

        return false;
    }
        
    publicKeyPath = privateKeyPath;
    publicKeyPath.replace(".key", "");
    publicKeyPath += ".pub";

    S9sFile pubKeyFile(publicKeyPath);
    if (!pubKeyFile.readTxtFile(publicKey) || publicKey.empty())
    {
        // Private key exists and valid, but
        PRINT_ERROR("Could not load public key (%s): %s",
                STR(publicKeyPath), 
                STR(pubKeyFile.errorString()));

        return false;
    }

    return true;
}

void
S9sBusinessLogic::executeCreateUser(
        S9sRpcClient        &client)
{
    S9sString errorString;
   
    if (client.canAuthenticate(errorString))
    {
        executeCreateUserThroughRpc(client);
    } else {
        executeCreateUserThroughPipe(client);
    }
}

/**
 * This is the method that can "bootstrap" the Cmon User management: it can
 * create a new user through a named pipe without password or a registered RSA
 * key.
 */
void
S9sBusinessLogic::executeCreateUserThroughPipe(
        S9sRpcClient        &client)
{
    S9sString      errorString;
    S9sOptions    *options  = S9sOptions::instance();
    S9sString      userName;
    S9sString      privateKeyPath;
    S9sString      pubKeyStr;
    S9sConfigFile  config;
    bool           success;
    S9sUser        user;
    S9sVariantMap  request;
    bool           useNewRpc  = true;

    if (client.detectVersion() &&
        (client.serverVersion().startsWith("1.4.1") ||
         client.serverVersion().startsWith("1.4.2")))
    {
        // cmon <= 1.4.2 requires different user creation request
        useNewRpc = false;
    }

    PRINT_VERBOSE("Detected controller '%s', using new API: %s",
        STR(client.serverVersion()), STR_BOOL(useNewRpc));

    if (options->nExtraArguments() != 1)
    {
        PRINT_ERROR(
                "One username should be passed as command line argument "
                "when creating new user.");

        options->setExitStatus(S9sOptions::BadOptions);
        return;
    }

    userName = options->extraArgument(0);

    /*
     * Now make sure that we save the specified username/controller into the 
     * user config file if there is no username/controller.
     */
    config.setFileName(options->defaultUserConfigFileName());
    PRINT_VERBOSE(
            "Saving Cmon user '%s' into config file at %s.",
            STR(userName), 
            STR(config.fileName()));

    if (!config.parseSourceFile())
    {
        PRINT_ERROR("Couldn't parse %s: %s",
                STR(config.fileName()), STR(config.errorString()));
        return;
    }

    if (!config.hasVariable("global", "cmon_user") &&
            !config.hasVariable("", "cmon_user"))
    {
        config.setVariable("global", "cmon_user",  userName);
    }

    if (!config.hasVariable("global", "controller") &&
            !config.hasVariable("", "controller"))
    {
        config.setVariable("global", "controller", options->controllerUrl(false));
    }

    if (!config.save(errorString))
    {
        PRINT_ERROR(
                "Could not update user configuration file: %s", 
                STR(errorString));
        
        return;
    }

    /*
     * Making sure we have an RSA key for the user.
     */
    privateKeyPath.sprintf("~/.s9s/%s.key", STR(userName));
    success = ensureHasAuthKey(privateKeyPath, pubKeyStr);
    if (!success)
    {
        if (useNewRpc)
        {
            if (!options->hasNewPassword())
            {
                PRINT_ERROR("No RSA key and no password for the new user.");
                options->setExitStatus(S9sOptions::Failed);
            }
        }
        else
        {
            // The old released API only supports keys.
            options->setExitStatus(S9sOptions::Failed);
        }

        return;
    }
    
    /*
     * Creating user through the pipe. 
     */
    if (options->isCreateRequested())
    {
        bool          oneSucceed = false;
        int           exitCode = 0;
        S9sString     sshCommand;
        S9sString     sudoCommand = "sudo ";
        S9sStringList fifos;

        S9sString controller = options->controllerHostName();
        if (controller.empty())
            controller = "127.0.0.1";

        fifos << "/var/lib/cmon/usermgmt.fifo";

        if (useNewRpc)
        {
            /*
             * We create a user object, then we create a createUser request.
             */
            user.setProperty("user_name",     userName);
            user.setProperty("title",         options->title());
            user.setProperty("first_name",    options->firstName());
            user.setProperty("last_name",     options->lastName());
            user.setProperty("email_address", options->emailAddress());
            user.setGroup(options->group());

            if (!pubKeyStr.empty())
                user.setPublicKey("No Name", pubKeyStr);

            request = S9sRpcClient::createUserRequest(
                    user,
                    options->newPassword(),
                    options->createGroup(),
                    options->forcePasswordUpdate());
            S9S_WARNING("-> \n%s", STR(request.toString()));
        }
        else
        {
            /*
             * For controller <= 1.4.2
             */
            request["user_name"] = userName;
            request["pubkey"]    = pubKeyStr;
            
            if (!options->title().empty())
                request["title"] = options->title();
            
            if (!options->firstName().empty())
                request["first_name"] = options->firstName();
            
            if (!options->lastName().empty())
                request["last_name"] = options->lastName();
            
            if (!options->group().empty())
                request["group"] = options->group();

            if (!options->emailAddress().empty())
                request["email_address"] = options->emailAddress();

            if (options->createGroup())
                request["create_group"] = true;
        }

        for (uint idx = 0; idx < fifos.size(); ++idx)
        {
            S9sString     escapedJson;
            S9sString     path = fifos.at(idx);
            S9sFile       file(path);

            // 
            // Building up a request for the user creation.
            //
            escapedJson = request.toString().escape();

            if (options->isJsonRequested())
                printf("Request: %s\n", STR(request.toString()));
            
            PRINT_VERBOSE("escapedJson: \n%s", STR(escapedJson));

            if (controller == "localhost" || controller == "127.0.0.1")
            {
                if (geteuid() == 0)
                {
                    // The effective user is root, no need to use sudo
                    sudoCommand = "";
                }

                sshCommand.sprintf(
                    "echo \"%s\" "
                    "| %s tee %s >/dev/null",
                    STR(escapedJson),
                    STR(sudoCommand),
                    STR(path));
            } else {
                if (S9sString(getenv("USER")) == "root")
                {
                    // The username for SSH is root, sudo not needed
                    sudoCommand = "";
                }

                sshCommand.sprintf(
                    "ssh -tt "
                    "-oUserKnownHostsFile=/dev/null "
                    "-oStrictHostKeyChecking=no "
                    "-oBatchMode=yes "
                    "-oPasswordAuthentication=no "
                    "-oConnectTimeout=30 "
                    " '%s' "
                    "'echo \"%s\" "
                    "| %s tee %s >/dev/null'",
                    STR(controller),
                    STR(escapedJson),
                    STR(sudoCommand),
                    STR(path));
            }

            PRINT_VERBOSE("Command: \n%s", STR(sshCommand));
            PRINT_VERBOSE(
                    "Tried to grant on %s:%s, exitCode=%d.",
                    STR(controller), STR(path), exitCode);

            exitCode    = ::system(STR(sshCommand));
            oneSucceed |= (exitCode == 0);

            if (exitCode != 0)
            {
                errorString.sprintf (
                    "SSH command exited with non-zero status: %d\n%s",
                    exitCode, STR(sshCommand));
            }
        }

        if (!oneSucceed)
        {
            PRINT_ERROR("%s", STR(errorString));
            options->setExitStatus(S9sOptions::JobFailed);

            return;
        } else {
            if (!options->isBatchRequested())
            {
                fprintf(stderr, 
                        "Grant user '%s' succeeded.\n", 
                        STR(userName));

                fflush(stderr);
            }
        }
    }
}

void
S9sBusinessLogic::executeCreateUserThroughRpc(
        S9sRpcClient        &client)
{
    S9sString      errorString;
    S9sOptions    *options  = S9sOptions::instance();
    S9sString      userName;
    S9sString      privateKeyPath;
    S9sString      pubKeyStr;
    S9sConfigFile  config;
    S9sUser        user;
    S9sVariantMap  request;
    bool           success;

    if (options->nExtraArguments() != 1)
    {
        PRINT_ERROR(
                "One username should be passed as command line argument "
                "when creating new user.");

        options->setExitStatus(S9sOptions::BadOptions);
        return;
    }

    userName = options->extraArgument(0);
    
    /*
     * Now make sure that we save the specified username/controller into the 
     * user config file if there is no username/controller.
     */
    config.setFileName(options->defaultUserConfigFileName());
    PRINT_VERBOSE(
            "Saving Cmon user '%s' into config file at %s.",
            STR(userName), 
            STR(config.fileName()));

    if (!config.parseSourceFile())
    {
        PRINT_ERROR("Couldn't parse %s: %s",
                STR(config.fileName()), STR(config.errorString()));
        return;
    }

    if (!config.hasVariable("global", "cmon_user") &&
            !config.hasVariable("", "cmon_user"))
    {
        config.setVariable("global", "cmon_user",  userName);
    }

    if (!config.hasVariable("global", "controller") &&
            !config.hasVariable("", "controller"))
    {
        config.setVariable("global", "controller", options->controllerUrl(false));
    }

    if (!config.save(errorString))
    {
        PRINT_ERROR(
                "Could not update user configuration file: %s", 
                STR(errorString));
        
        return;
    }
    
    /*
     * Making sure we have an RSA key for the user.
     */
    privateKeyPath.sprintf("~/.s9s/%s.key", STR(userName));
    success = ensureHasAuthKey(privateKeyPath, pubKeyStr);
    if (!success)
    {
        if (options->isGenerateKeyRequested())
        {
            options->setExitStatus(S9sOptions::Failed);
            return;
        }
    }

        
    /*
     * We create a user object, then we create a createUser request.
     */
    user.setProperty("user_name",     userName);
    user.setProperty("title",         options->title());
    user.setProperty("first_name",    options->firstName());
    user.setProperty("last_name",     options->lastName());
    user.setProperty("email_address", options->emailAddress());
    user.setGroup(options->group());
    user.setPublicKey("No Name", pubKeyStr);

    success = client.createUser(
            user,
            options->newPassword(),
            options->createGroup(),
            options->forcePasswordUpdate());

    client.printMessages("User created.", success);
    client.setExitStatus();
}


void
S9sBusinessLogic::executeMaintenanceCreate(
        S9sRpcClient &client)
{
    S9sOptions    *options = S9sOptions::instance();
    S9sRpcReply    reply;
    bool           success;

    /*
     * Running the request on the controller.
     */
    success = client.createMaintenance();
    reply   = client.reply();
    if (success)
    {
        if (options->isJsonRequested())
        {
            reply.printJsonFormat();
        } else if (!options->isBatchRequested()) 
        {
            printf("%s\n", STR(reply.uuid()));
        }
    } else {
        if (options->isJsonRequested())
            reply.printJsonFormat();
        else
            PRINT_ERROR("%s", STR(client.errorString()));
    }
}


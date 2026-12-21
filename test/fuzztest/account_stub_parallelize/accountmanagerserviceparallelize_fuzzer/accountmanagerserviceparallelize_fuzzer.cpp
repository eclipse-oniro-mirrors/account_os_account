/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "accountmanagerserviceparallelize_fuzzer.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <fuzzer/FuzzedDataProvider.h>

#define private public
#include "account_mgr_service.h"
#include "ohos_account_manager.h"
#undef private
#include "account_info.h"
#include "account_log_wrapper.h"
#include "distributed_account_event_service.h"
#include "nativetoken_kit.h"
#include "accesstoken_kit.h"
#include "token_setproc.h"

using namespace OHOS;
using namespace OHOS::AccountSA;
using namespace OHOS::Security::AccessToken;

namespace {
constexpr size_t MAX_STRING_LEN = 64;
constexpr int32_t MAX_TEST_ID = 10738;

AccountMgrService* g_service = nullptr;

OhosAccountInfo GenerateOhosAccountInfo(FuzzedDataProvider &fdp)
{
    OhosAccountInfo info;
    info.name_ = fdp.ConsumeRandomLengthString(MAX_STRING_LEN);
    info.uid_ = fdp.ConsumeRandomLengthString(MAX_STRING_LEN);
    info.status_ = fdp.ConsumeIntegral<int32_t>();
    info.callingUid_ = fdp.ConsumeIntegral<int32_t>();
    info.nickname_ = fdp.ConsumeRandomLengthString(MAX_STRING_LEN);
    info.avatar_ = fdp.ConsumeRandomLengthString(MAX_STRING_LEN);
    info.scalableData_ = fdp.ConsumeRandomLengthString(MAX_STRING_LEN);
    return info;
}

int32_t ConsumeLocalId(FuzzedDataProvider &fdp)
{
    return fdp.ConsumeBool() ? (fdp.ConsumeIntegral<int32_t>() % MAX_TEST_ID) : fdp.ConsumeIntegral<int32_t>();
}
}

void UpdateOhosAccountInfo(FuzzedDataProvider &fdp)
{
    std::string accountName = fdp.ConsumeRandomLengthString(MAX_STRING_LEN);
    std::string uid = fdp.ConsumeRandomLengthString(MAX_STRING_LEN);
    std::string eventStr = fdp.ConsumeRandomLengthString(MAX_STRING_LEN);
    g_service->UpdateOhosAccountInfo(accountName, uid, eventStr);
}

void SetOhosAccountInfo(FuzzedDataProvider &fdp)
{
    OhosAccountInfo info = GenerateOhosAccountInfo(fdp);
    std::string eventStr = fdp.ConsumeRandomLengthString(MAX_STRING_LEN);
    g_service->SetOhosAccountInfo(info, eventStr);
}

void SetOsAccountDistributedInfo(FuzzedDataProvider &fdp)
{
    int32_t localId = ConsumeLocalId(fdp);
    OhosAccountInfo info = GenerateOhosAccountInfo(fdp);
    std::string eventStr = fdp.ConsumeRandomLengthString(MAX_STRING_LEN);
    g_service->SetOsAccountDistributedInfo(localId, info, eventStr);
}

void QueryOhosAccountInfo(FuzzedDataProvider &fdp)
{
    std::string accountName;
    std::string uid;
    int32_t status = 0;
    g_service->QueryOhosAccountInfo(accountName, uid, status);
}

void QueryDistributedVirtualDeviceId(FuzzedDataProvider &fdp)
{
    std::string dvid;
    g_service->QueryDistributedVirtualDeviceId(dvid);
}

void QueryDistributedVirtualDeviceIdByBundle(FuzzedDataProvider &fdp)
{
    std::string bundleName = fdp.ConsumeRandomLengthString(MAX_STRING_LEN);
    int32_t localId = ConsumeLocalId(fdp);
    std::string dvid;
    g_service->QueryDistributedVirtualDeviceId(bundleName, localId, dvid);
}

void QueryOsAccountDistributedInfo(FuzzedDataProvider &fdp)
{
    int32_t localId = ConsumeLocalId(fdp);
    std::string accountName;
    std::string uid;
    int32_t status = 0;
    g_service->QueryOsAccountDistributedInfo(localId, accountName, uid, status);
}

void GetOhosAccountInfo(FuzzedDataProvider &fdp)
{
    OhosAccountInfo info;
    g_service->GetOhosAccountInfo(info);
}

void GetOsAccountDistributedInfo(FuzzedDataProvider &fdp)
{
    int32_t localId = ConsumeLocalId(fdp);
    OhosAccountInfo info;
    g_service->GetOsAccountDistributedInfo(localId, info);
}

void QueryDeviceAccountId(FuzzedDataProvider &fdp)
{
    int32_t accountId = 0;
    g_service->QueryDeviceAccountId(accountId);
}

void SubscribeDistributedAccountEvent(FuzzedDataProvider &fdp)
{
    int32_t typeInt = fdp.ConsumeBool() ? (fdp.ConsumeIntegral<int32_t>() % 4) : fdp.ConsumeIntegral<int32_t>();
    sptr<IRemoteObject> listener = fdp.ConsumeBool()
        ? DistributedAccountEventService::GetInstance()->AsObject()
        : nullptr;
    g_service->SubscribeDistributedAccountEvent(typeInt, listener);
}

void UnsubscribeDistributedAccountEvent(FuzzedDataProvider &fdp)
{
    int32_t typeInt = fdp.ConsumeBool() ? (fdp.ConsumeIntegral<int32_t>() % 4) : fdp.ConsumeIntegral<int32_t>();
    sptr<IRemoteObject> listener = fdp.ConsumeBool()
        ? DistributedAccountEventService::GetInstance()->AsObject()
        : nullptr;
    g_service->UnsubscribeDistributedAccountEvent(typeInt, listener);
}

void GetAppAccountService(FuzzedDataProvider &fdp)
{
    sptr<IRemoteObject> result;
    g_service->GetAppAccountService(result);
}

void GetOsAccountService(FuzzedDataProvider &fdp)
{
    sptr<IRemoteObject> result;
    g_service->GetOsAccountService(result);
}

void GetAccountIAMService(FuzzedDataProvider &fdp)
{
    sptr<IRemoteObject> result;
    g_service->GetAccountIAMService(result);
}

void GetDomainAccountService(FuzzedDataProvider &fdp)
{
    sptr<IRemoteObject> result;
    g_service->GetDomainAccountService(result);
}

void GetAuthorizationService(FuzzedDataProvider &fdp)
{
    sptr<IRemoteObject> result;
    g_service->GetAuthorizationService(result);
}

void GetOsAccountSubspaceService(FuzzedDataProvider &fdp)
{
    sptr<IRemoteObject> result;
    g_service->GetOsAccountSubspaceService(result);
}

void GetOsAccountForegroundSubProfileId(FuzzedDataProvider &fdp)
{
    int32_t subProfileId = 0;
    g_service->GetOsAccountForegroundSubProfileId(subProfileId);
}

void GetOsAccountForegroundSubProfileIdByOsAccount(FuzzedDataProvider &fdp)
{
    int32_t osAccountId = fdp.ConsumeIntegral<int32_t>();
    int32_t subProfileId = 0;
    g_service->GetOsAccountForegroundSubProfileId(osAccountId, subProfileId);
}

void GetOsAccountSubProfileIds(FuzzedDataProvider &fdp)
{
    std::vector<int32_t> subProfileIds;
    g_service->GetOsAccountSubProfileIds(subProfileIds);
}

void GetOsAccountSubProfileIdsByOsAccount(FuzzedDataProvider &fdp)
{
    int32_t osAccountId = fdp.ConsumeIntegral<int32_t>();
    std::vector<int32_t> subProfileIds;
    g_service->GetOsAccountSubProfileIds(osAccountId, subProfileIds);
}

void GetOsAccountLocalIdForSubProfile(FuzzedDataProvider &fdp)
{
    int32_t subProfileId = fdp.ConsumeIntegral<int32_t>();
    int32_t osAccountId = 0;
    g_service->GetOsAccountLocalIdForSubProfile(subProfileId, osAccountId);
}

void GetOsAccountSubProfile(FuzzedDataProvider &fdp)
{
    int32_t subProfileId = fdp.ConsumeIntegral<int32_t>();
    OsAccountSubspaceResult result;
    OhosAccountInfo distributedInfo;
    g_service->GetOsAccountSubProfile(subProfileId, result, distributedInfo);
}

void GetOsAccountSubProfileByOsAccount(FuzzedDataProvider &fdp)
{
    int32_t osAccountId = fdp.ConsumeIntegral<int32_t>();
    int32_t subProfileId = fdp.ConsumeIntegral<int32_t>();
    OsAccountSubspaceResult result;
    OhosAccountInfo distributedInfo;
    g_service->GetOsAccountSubProfile(osAccountId, subProfileId, result, distributedInfo);
}

void GetOsAccountSubProfileId(FuzzedDataProvider &fdp)
{
    int32_t osAccountId = fdp.ConsumeIntegral<int32_t>();
    int32_t appIndex = fdp.ConsumeIntegral<int32_t>();
    int32_t subProfileId = 0;
    g_service->GetOsAccountSubProfileId(osAccountId, appIndex, subProfileId);
}

void GetOsAccountSubProfileIdByToken(FuzzedDataProvider &fdp)
{
    uint32_t tokenId = fdp.ConsumeIntegral<uint32_t>();
    int32_t subProfileId = 0;
    g_service->GetOsAccountSubProfileId(tokenId, subProfileId);
}

void GetOsAccountSubProfileIndex(FuzzedDataProvider &fdp)
{
    int32_t osAccountId = fdp.ConsumeIntegral<int32_t>();
    int32_t subProfileId = fdp.ConsumeIntegral<int32_t>();
    int32_t index = 0;
    g_service->GetOsAccountSubProfileIndex(osAccountId, subProfileId, index);
}

void SequenceTest(FuzzedDataProvider &fdp)
{
    std::string accountName = fdp.ConsumeRandomLengthString(MAX_STRING_LEN);
    std::string uid = fdp.ConsumeRandomLengthString(MAX_STRING_LEN);
    std::string eventStr = fdp.ConsumeRandomLengthString(MAX_STRING_LEN);
    g_service->UpdateOhosAccountInfo(accountName, uid, eventStr);

    std::string queryName;
    std::string queryUid;
    int32_t status = 0;
    g_service->QueryOhosAccountInfo(queryName, queryUid, status);

    OhosAccountInfo info;
    g_service->GetOhosAccountInfo(info);

    OhosAccountInfo setInfo = GenerateOhosAccountInfo(fdp);
    g_service->SetOhosAccountInfo(setInfo, eventStr);

    std::string dvid;
    g_service->QueryDistributedVirtualDeviceId(dvid);

    int32_t deviceId = 0;
    g_service->QueryDeviceAccountId(deviceId);

    int32_t typeInt = fdp.ConsumeIntegral<int32_t>() % 4;
    sptr<IRemoteObject> listener = DistributedAccountEventService::GetInstance()->AsObject();
    g_service->SubscribeDistributedAccountEvent(typeInt, listener);
    g_service->UnsubscribeDistributedAccountEvent(typeInt, listener);

    sptr<IRemoteObject> osAccountSvc;
    g_service->GetOsAccountService(osAccountSvc);
}

void Test(FuzzedDataProvider &fdp)
{
    if (g_service == nullptr) {
        return;
    }
    auto func = fdp.PickValueInArray({
        UpdateOhosAccountInfo,
        SetOhosAccountInfo,
        SetOsAccountDistributedInfo,
        QueryOhosAccountInfo,
        QueryDistributedVirtualDeviceId,
        QueryDistributedVirtualDeviceIdByBundle,
        QueryOsAccountDistributedInfo,
        GetOhosAccountInfo,
        GetOsAccountDistributedInfo,
        QueryDeviceAccountId,
        SubscribeDistributedAccountEvent,
        UnsubscribeDistributedAccountEvent,
        GetAppAccountService,
        GetOsAccountService,
        GetAccountIAMService,
        GetDomainAccountService,
        GetAuthorizationService,
        GetOsAccountSubspaceService,
        GetOsAccountForegroundSubProfileId,
        GetOsAccountForegroundSubProfileIdByOsAccount,
        GetOsAccountSubProfileIds,
        GetOsAccountSubProfileIdsByOsAccount,
        GetOsAccountLocalIdForSubProfile,
        GetOsAccountSubProfile,
        GetOsAccountSubProfileByOsAccount,
        GetOsAccountSubProfileId,
        GetOsAccountSubProfileIdByToken,
        GetOsAccountSubProfileIndex,
        SequenceTest,
    });
    func(fdp);
}

void NativeTokenGet()
{
    uint64_t tokenId;
    const char *perms[] = {
        "ohos.permission.MANAGE_LOCAL_ACCOUNTS",
        "ohos.permission.GET_LOCAL_ACCOUNT_IDENTIFIERS",
        "ohos.permission.GET_LOCAL_ACCOUNTS",
        "ohos.permission.INTERACT_ACROSS_LOCAL_ACCOUNTS",
    };
    NativeTokenInfoParams infoInstance = {
        .dcapsNum = 0,
        .permsNum = 4,
        .aclsNum = 0,
        .perms = perms,
        .acls = nullptr,
        .aplStr = "system_core",
    };
    infoInstance.processName = "AccountManagerServiceParallelize";
    tokenId = GetAccessTokenId(&infoInstance);
    SetSelfTokenID(tokenId);
    AccessTokenKit::ReloadNativeTokenInfo();
}

extern "C" int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    NativeTokenGet();
    OhosAccountManager::GetInstance().OnInitialize();
    g_service = &AccountMgrService::GetInstance();
    g_service->state_ = ServiceRunningState::STATE_RUNNING;
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    FuzzedDataProvider fdp(data, size);
    Test(fdp);
    return 0;
}

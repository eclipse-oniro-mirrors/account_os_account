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
#include "acquireauthorization_fuzzer.h"
#include <cstddef>
#include <string>
#include <vector>
#include "account_log_wrapper.h"
#include "account_test_common.h"
#include "accesstoken_kit.h"
#include "authorization_callback.h"
#include "authorization_callback_stub.h"
#include "authorization_client.h"
#include "authorization_common.h"
#include "fuzz_data.h"
#include "ipc_skeleton.h"
#include "token_setproc.h"

using namespace std;
using namespace OHOS::AccountSA;
using namespace OHOS::Security::AccessToken;

namespace {
const int32_t ROOT_UID = 0;
static uint64_t g_permTokenID = 0;
static uint64_t g_nonSysAppTokenID = 0;
static uint64_t g_origTokenID = 0;
static bool g_permissionReady = false;

static uint64_t AllocNonSystemAppHapToken()
{
    MockTokenId("foundation");
    HapPolicyParams hapPolicyParams = {
        .apl = APL_NORMAL,
        .domain = "fuzz.domain",
        .permList = {},
        .permStateList = {}
    };
    HapInfoParams hapInfoParams = {
        .userID = 998,
        .bundleName = "com.ohos.fuzz.nonsysapp",
        .instIndex = 0,
        .appIDDesc = "fuzz_test",
        .apiVersion = 8,
        .isSystemApp = false
    };
    AccessTokenIDEx tokenIdEx = AccessTokenKit::AllocHapToken(hapInfoParams, hapPolicyParams);
    return tokenIdEx.tokenIDEx;
}

static void InitPermission()
{
    if (g_permissionReady) {
        return;
    }
    g_permissionReady = true;
    setuid(ROOT_UID);
    g_origTokenID = OHOS::IPCSkeleton::GetSelfTokenID();
    g_nonSysAppTokenID = AllocNonSystemAppHapToken();
    AllocPermission({"ohos.permission.ACQUIRE_LOCAL_ACCOUNT_AUTHORIZATION"}, g_permTokenID, true);
    SetSelfTokenID(g_origTokenID);
}
}

class MockAuthorizationCallback : public OHOS::AccountSA::AuthorizationCallback {
public:
    MockAuthorizationCallback() = default;
    virtual ~MockAuthorizationCallback() = default;
    OHOS::ErrCode OnResult(int32_t resultCode, const OHOS::AccountSA::AuthorizationResult& result) override
    {
        return OHOS::ERR_OK;
    }

    OHOS::ErrCode OnConnectAbility(const OHOS::AccountSA::ConnectAbilityInfo &info,
        const OHOS::sptr<OHOS::IRemoteObject> &callback) override
    {
        return OHOS::ERR_OK;
    }
};

namespace OHOS {
bool AcquireAuthorizationFuzzTest(const uint8_t* data, size_t size)
{
    if ((data == nullptr) || (size == 0)) {
        return false;
    }
    FuzzData fuzzData(data, size);
    InitPermission();
    uint8_t mode = fuzzData.GetData<uint8_t>() % 3;
    if (mode == 0 && g_nonSysAppTokenID != 0) {
        SetSelfTokenID(g_nonSysAppTokenID);
    } else if (mode == 1) {
        SetSelfTokenID(g_origTokenID);
    } else {
        SetSelfTokenID(g_permTokenID);
    }
    std::string privilege = fuzzData.GenerateString();

    // Create AcquireAuthorizationOptions with fuzz data
    AcquireAuthorizationOptions options;
    options.hasContext = fuzzData.GenerateBool();
    options.isReuseNeeded = fuzzData.GenerateBool();
    options.isInteractionAllowed = fuzzData.GenerateBool();

    // Generate challenge data
    uint32_t challengeSize = fuzzData.GetData<uint32_t>() % 128;
    for (uint32_t i = 0; i < challengeSize; i++) {
        options.challenge.push_back(fuzzData.GetData<uint8_t>());
    }
    // Create callback with different strategies
    uint32_t callbackType = fuzzData.GetData<uint32_t>() % 2;
    if (callbackType == 1) {
        auto callback = std::make_shared<MockAuthorizationCallback>();
        AuthorizationClient::GetInstance().AcquireAuthorization(privilege, options, callback);
    } else {
        // nullptr case - test error handling
        AuthorizationClient::GetInstance().AcquireAuthorization(privilege, options, nullptr);
    }
    return true;
}
}

/* Fuzzer entry point */
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    /* Run your code on data */
    OHOS::AcquireAuthorizationFuzzTest(data, size);
    return 0;
}

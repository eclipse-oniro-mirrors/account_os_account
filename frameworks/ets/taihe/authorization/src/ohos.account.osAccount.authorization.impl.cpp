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

#include "account_log_wrapper.h"
#include "account_error_no.h"
#include "authorization_client.h"
#include "authorization_callback.h"
#include "authorization_common.h"
#include "authorization_privilege.h"
#include "napi_account_error.h"
#include "ohos.account.osAccount.authorization.impl.hpp"
#include "ohos.account.osAccount.authorization.proj.hpp"
#include "taihe/runtime.hpp"
#include "taihe_authorization_callback_base.h"

using namespace taihe;
using namespace OHOS;
using namespace ohos::account::osAccount::authorization;

namespace {
using OHOS::AccountSA::ACCOUNT_LABEL;

AuthorizationResultCode::key_t ConvertToAuthorizationResultCodeKey(AccountSA::AuthorizationResultCode type)
{
    switch (type) {
        case AccountSA::AuthorizationResultCode::AUTHORIZATION_SUCCESS:
            return AuthorizationResultCode::key_t::AUTHORIZATION_GRANTED;
        case AccountSA::AuthorizationResultCode::AUTHORIZATION_CANCELED:
            return AuthorizationResultCode::key_t::AUTHORIZATION_CANCELED;
        case AccountSA::AuthorizationResultCode::AUTHORIZATION_DENIED:
            return AuthorizationResultCode::key_t::AUTHORIZATION_DENIED;
        case AccountSA::AuthorizationResultCode::AUTHORIZATION_PRIVILEGE_NOT_SUPPORTED:
            return AuthorizationResultCode::key_t::AUTHORIZATION_NOT_SUPPORTED;
        default:
            return AuthorizationResultCode::key_t::AUTHORIZATION_DENIED;
    }
}
void SetAuthorizationBusinessError(int32_t nativeErrCode)
{
    if (nativeErrCode == ERR_OK) {
        return;
    }
    int32_t jsErrCode = OHOS::AuthorizationPublicConvertToJsErrCode(nativeErrCode);
    std::string errMsg = OHOS::ConvertToJsErrMsg(jsErrCode);
    taihe::set_business_error(jsErrCode, errMsg.c_str());
}

void AccountTaiheThrow(const std::string &funcName, int32_t errCode, const std::string &errMsg)
{
    ACCOUNT_LOGE("%{public}s failed, errorCode:%{public}d, errorMessage:%{public}s.",
        funcName.c_str(), errCode, errMsg.c_str());
    taihe::set_business_error(errCode, errMsg.c_str());
}

static ohos::account::osAccount::authorization::AuthorizationResult InitializeAuthorizationResult()
{
    return ohos::account::osAccount::authorization::AuthorizationResult{
        .resultCode = AuthorizationResultCode(AuthorizationResultCode::key_t::AUTHORIZATION_GRANTED),
        .privilege = Privilege::from_value("")
    };
}

using TaiheAuthPublicCallback = OHOS::AccountSA::TaiheAuthorizationCallback<
    ohos::account::osAccount::authorization::AuthorizationResult>;

using TaiheBatchAuthPublicCallback = OHOS::AccountSA::TaiheAuthorizationCallback<
    taihe::map<Privilege, ohos::account::osAccount::authorization::AuthorizationResult>>;

using BatchAuthResultMap = taihe::map<Privilege, ohos::account::osAccount::authorization::AuthorizationResult>;

static ohos::account::osAccount::authorization::AuthorizationResult BuildPublicAuthorizationResult(
    const OHOS::AccountSA::AuthorizationResult &result, const std::string &privilege)
{
    return ohos::account::osAccount::authorization::AuthorizationResult{
        .resultCode = AuthorizationResultCode(ConvertToAuthorizationResultCodeKey(result.resultCode)),
        .privilege = Privilege::from_value(privilege)
    };
}

static BatchAuthResultMap BuildBatchAuthorizationResult(
    const std::vector<OHOS::AccountSA::AuthorizationResult> &results)
{
    taihe::map<Privilege, ohos::account::osAccount::authorization::AuthorizationResult> resultMap;
    for (const auto &result : results) {
        auto taiheResult = ohos::account::osAccount::authorization::AuthorizationResult{
            .resultCode = AuthorizationResultCode(ConvertToAuthorizationResultCodeKey(result.resultCode)),
            .privilege = Privilege::from_value(result.privilege)
        };
        resultMap.emplace(Privilege::from_value(result.privilege), taiheResult);
    }
    return resultMap;
}

static ohos::account::osAccount::authorization::AuthorizationResult WaitForAuthorizationResult(
    const std::shared_ptr<TaiheAuthPublicCallback>& callback)
{
    std::unique_lock<std::mutex> lock(callback->mutex_);
    callback->cv_.wait(lock, [callback] { return callback->onResultCalled_; });

    if (callback->errCode_ != ERR_OK) {
        ACCOUNT_LOGE("AcquireAuthorization failed with errCode: %{public}d", callback->errCode_);
        int32_t jsErrCode = OHOS::AuthorizationPublicConvertToJsErrCode(callback->errCode_);
        std::string errMsg = OHOS::ConvertToJsErrMsg(jsErrCode);
        taihe::set_business_error(jsErrCode, errMsg.c_str());
        return InitializeAuthorizationResult();
    }
    return callback->BuildTaiheResult();
}

static BatchAuthResultMap WaitForBatchAuthorizationResult(
    const std::shared_ptr<TaiheBatchAuthPublicCallback>& callback)
{
    std::unique_lock<std::mutex> lock(callback->mutex_);
    callback->cv_.wait(lock, [callback] { return callback->onResultCalled_; });

    if (callback->errCode_ != ERR_OK) {
        AccountTaiheThrow("WaitForBatchAuthorizationResult",
            OHOS::AuthorizationPublicConvertToJsErrCode(callback->errCode_),
            OHOS::ConvertToJsErrMsg(OHOS::AuthorizationPublicConvertToJsErrCode(callback->errCode_)));
        return BatchAuthResultMap();
    }
    return callback->BuildTaiheResult();
}

class AuthorizationManagerImpl {
public:
    AuthorizationManagerImpl() {}

    ohos::account::osAccount::authorization::AuthorizationResult AcquireAuthorizationPromise(
        Privilege privilege, uintptr_t context)
    {
        ani_env *env = get_env();
        std::string privilegeStr = privilege.get_value();
        ohos::account::osAccount::authorization::AuthorizationResult taiheResult = InitializeAuthorizationResult();

        auto authContext = std::make_shared<OHOS::AccountSA::TaiheAcquireAuthorizationContext>(env);
        authContext->hasOptions = true;
        authContext->options.hasContext = true;
        authContext->isPublicApi = true;

        bool isContextValid = false;
        ani_object aniContext = reinterpret_cast<ani_object>(context);
        if (authContext->FillInfoFromContext(aniContext)) {
            if (authContext->IsUIAbilityContext()) {
                isContextValid = true;
            } else {
                ACCOUNT_LOGE("Context is not UIAbilityContext, not supported in public API");
                std::string errMsg = ConvertToJsErrMsg(ERR_JS_PARAMETER_ERROR);
                taihe::set_business_error(ERR_JS_PARAMETER_ERROR, errMsg.c_str());
                return taiheResult;
            }
        }

        auto callback = std::make_shared<TaiheAuthPublicCallback>(authContext, privilegeStr,
            BuildPublicAuthorizationResult, InitializeAuthorizationResult());
        ErrCode errCode = OHOS::AccountSA::AuthorizationClient::GetInstance().AcquireAuthorizationForPublic(
            {privilegeStr}, isContextValid, callback);
        if (errCode != ERR_OK) {
            SetAuthorizationBusinessError(errCode);
            return taiheResult;
        }
        return WaitForAuthorizationResult(callback);
    }

    BatchAuthResultMap AcquireBatchAuthorizationPromise(
        taihe::array_view<Privilege> privileges, uintptr_t context)
    {
        ani_env *env = get_env();
        std::vector<std::string> privilegeStrs;
        for (size_t i = 0; i < privileges.size(); ++i) {
            privilegeStrs.push_back(privileges[i].get_value());
        }
        if (privilegeStrs.empty()) {
            AccountTaiheThrow("AcquireBatchAuthorizationPromise", ERR_JS_INVALID_PARAMETER,
                ConvertToJsErrMsg(ERR_JS_INVALID_PARAMETER));
            return BatchAuthResultMap();
        }
        if (privilegeStrs.size() > OHOS::AccountSA::MAX_BATCH_PRIVILEGE_COUNT) {
            AccountTaiheThrow("AcquireBatchAuthorizationPromise", ERR_JS_INVALID_PARAMETER,
                ConvertToJsErrMsg(ERR_JS_INVALID_PARAMETER));
            return BatchAuthResultMap();
        }

        auto authContext = std::make_shared<OHOS::AccountSA::TaiheAcquireAuthorizationContext>(env);
        authContext->hasOptions = true;
        authContext->options.hasContext = true;
        authContext->isPublicApi = true;

        bool isContextValid = false;
        ani_object aniContext = reinterpret_cast<ani_object>(context);
        if (authContext->FillInfoFromContext(aniContext)) {
            if (authContext->IsUIAbilityContext()) {
                isContextValid = true;
            } else {
                AccountTaiheThrow("AcquireBatchAuthorizationPromise", ERR_JS_PARAMETER_ERROR,
                    ConvertToJsErrMsg(ERR_JS_PARAMETER_ERROR));
                return BatchAuthResultMap();
            }
        }

        auto callback = std::make_shared<TaiheBatchAuthPublicCallback>(authContext,
            BuildBatchAuthorizationResult, BatchAuthResultMap());
        ErrCode errCode = OHOS::AccountSA::AuthorizationClient::GetInstance().AcquireAuthorizationForPublic(
            privilegeStrs, isContextValid, callback);
        if (errCode != ERR_OK) {
            AccountTaiheThrow("AcquireBatchAuthorizationPromise",
                OHOS::AuthorizationPublicConvertToJsErrCode(errCode),
                OHOS::ConvertToJsErrMsg(OHOS::AuthorizationPublicConvertToJsErrCode(errCode)));
            return BatchAuthResultMap();
        }
        return WaitForBatchAuthorizationResult(callback);
    }

    bool HasAuthorizationPromise(Privilege privilege)
    {
        std::string privilegeStr = privilege.get_value();
        bool isAuthorized = false;
        ErrCode errCode = OHOS::AccountSA::AuthorizationClient::GetInstance().HasAuthorizationForPublic(
            privilegeStr, isAuthorized);
        if (errCode != ERR_OK) {
            SetAuthorizationBusinessError(errCode);
            return false;
        }
        return isAuthorized;
    }
};

AuthorizationManager GetAuthorizationManager()
{
    return make_holder<AuthorizationManagerImpl, AuthorizationManager>();
}

} // namespace

TH_EXPORT_CPP_API_GetAuthorizationManager(GetAuthorizationManager);

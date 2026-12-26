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

#include "authorization_common_unmarshalling_fuzzer.h"

#include <cstddef>
#include <string>
#include <vector>
#include "authorization_common.h"
#include "fuzz_data.h"
#include "message_parcel.h"

using namespace std;
using namespace OHOS::AccountSA;
using OHOS::MessageParcel;
using OHOS::FuzzData;

namespace {
constexpr uint8_t PARCELABLE_TYPE_COUNT = 5;
constexpr uint8_t STRATEGY_COUNT = 3;
constexpr uint8_t MAX_INT32_WRITE_COUNT = 9;
constexpr uint8_t MAX_VECTOR_LEN = 16;

enum ParcelableType : uint8_t {
    TYPE_CONNECT_ABILITY_INFO = 0,
    TYPE_AUTHORIZATION_RESULT = 1,
    TYPE_ACQUIRE_OPTIONS = 2,
    TYPE_CHECK_RESULT = 3,
    TYPE_ADMIN_RESULT = 4,
};

template<typename T>
void TestUnmarshallingTyped(MessageParcel &parcel)
{
    T *info = T::Unmarshalling(parcel);
    if (info != nullptr) {
        MessageParcel outParcel;
        info->Marshalling(outParcel);
        delete info;
    }
}

template<typename T>
void TestUnmarshallingWithCopy(MessageParcel &parcel)
{
    T *info = T::Unmarshalling(parcel);
    if (info != nullptr) {
        MessageParcel outParcel;
        info->Marshalling(outParcel);
        T copy = *info;
        delete info;
    }
}

void FillParcel(MessageParcel &parcel, FuzzData &fuzzData, const uint8_t *data, size_t size)
{
    uint8_t strategy = fuzzData.GetData<uint8_t>() % STRATEGY_COUNT;
    if (strategy == 0) {
        return;
    }
    if (strategy == 1) {
        uint8_t count = fuzzData.GetData<uint8_t>() % MAX_INT32_WRITE_COUNT;
        for (uint8_t i = 0; i < count; i++) {
            parcel.WriteInt32(fuzzData.GetData<int32_t>());
        }
        return;
    }
    size_t remaining = size - fuzzData.pos_;
    if (remaining > 0) {
        parcel.WriteBuffer(data + fuzzData.pos_, remaining);
    }
}

void TestUnmarshalling(MessageParcel &parcel, uint8_t typeSelector)
{
    switch (static_cast<ParcelableType>(typeSelector % PARCELABLE_TYPE_COUNT)) {
        case TYPE_CONNECT_ABILITY_INFO:
            TestUnmarshallingWithCopy<ConnectAbilityInfo>(parcel);
            break;
        case TYPE_AUTHORIZATION_RESULT:
            TestUnmarshallingWithCopy<AuthorizationResult>(parcel);
            break;
        case TYPE_ACQUIRE_OPTIONS:
            TestUnmarshallingTyped<AcquireAuthorizationOptions>(parcel);
            break;
        case TYPE_CHECK_RESULT:
            TestUnmarshallingTyped<CheckAuthorizationResult>(parcel);
            break;
        case TYPE_ADMIN_RESULT:
            TestUnmarshallingTyped<AdminAuthorizationResult>(parcel);
            break;
        default:
            break;
    }
}

void TestUtilityFunctions(FuzzData &fuzzData)
{
    std::vector<uint8_t> vec;
    uint8_t vecLen = fuzzData.GetData<uint8_t>() % MAX_VECTOR_LEN;
    for (uint8_t i = 0; i < vecLen; i++) {
        vec.push_back(fuzzData.GetData<uint8_t>());
    }
    std::string str;
    TransVectorU8ToString(vec, str);
    std::vector<uint8_t> vecOut;
    TransStringToVectorU8(vecOut, str);
}
}

namespace OHOS {
bool AuthorizationCommonUnmarshallingFuzzTest(const uint8_t* data, size_t size)
{
    if ((data == nullptr) || (size == 0)) {
        return false;
    }
    FuzzData fuzzData(data, size);
    uint8_t typeSelector = fuzzData.GetData<uint8_t>();
    MessageParcel parcel;
    FillParcel(parcel, fuzzData, data, size);
    TestUnmarshalling(parcel, typeSelector);
    TestUtilityFunctions(fuzzData);
    return true;
}
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    OHOS::AuthorizationCommonUnmarshallingFuzzTest(data, size);
    return 0;
}

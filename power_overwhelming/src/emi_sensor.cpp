// <copyright file="emi_sensor.cpp" company="Visualisierungsinstitut der Universität Stuttgart">
// Copyright © 2021 - 2026 Visualisierungsinstitut der Universität Stuttgart.
// Licensed under the MIT licence. See LICENCE file for details.
// </copyright>
// <author>Christoph Müller</author>

#include "emi_sensor.h"

#include <algorithm>
#include <stdexcept>
#include <system_error>

#include "sensor_description_builder.h"
#include "setup_api.h"


/*
 * PWROWG_DETAIL_NAMESPACE::emi_sensor::descriptions
 */
std::size_t PWROWG_DETAIL_NAMESPACE::emi_sensor::descriptions(
        _When_(dst != nullptr, _Out_writes_opt_(cnt)) sensor_description *dst,
        _In_ std::size_t cnt,
        _In_ const configuration_type& config) {
    std::size_t retval = 0;

#if defined(_WIN32)
    if (dst == nullptr) {
        cnt = 0;
    }

    detail::enumerate_device_interface(::GUID_DEVICE_ENERGY_METER,
            [dst, cnt, &retval](HDEVINFO h, SP_DEVICE_INTERFACE_DATA& d) {
        const auto energy_type = sensor_type::software | sensor_type::energy;
        const auto power_type = sensor_type::software | sensor_type::power;
        const auto editable_type = sensor_type::system | sensor_type::cpu
            | sensor_type::gpu;
        auto path = detail::get_device_path(h, d);
        auto dev = emi_device_factory::create(path);

        auto builder = sensor_description_builder::create()
            .with_path(path)
            .with_class(configuration_type::id);

        switch (dev->version().EmiVersion) {
            case EMI_VERSION_V1:
                if (retval < cnt) {
                    const auto md = dev->metadata_as<EMI_METADATA_V1>();
                    builder.with_vendor(md->HardwareOEM)
                        .with_name(L"%s %hu", md->HardwareModel,
                            md->HardwareRevision)
                        .with_id(L"EMI/%s", path.c_str())
                        .with_type(power_type)
                        .with_editable_type(editable_type)
                        .produces(reading_type::floating_point)
                        .measured_in(reading_unit::watt);
                    dst[retval] = builder.build();
                }
                ++retval;

                //if (retval < cnt) {
                //    const auto md = dev->metadata_as<EMI_METADATA_V1>();
                //    builder.with_name(L"%s %hu (accumulated energy)",
                //            md->HardwareModel, md->HardwareRevision)
                //        .with_id(L"EMI/%s/accumulated", path.c_str())
                //        .with_type(energy_type)
                //        .with_editable_type(editable_type)
                //        .produces(reading_type::floating_point)
                //        .measured_in(reading_unit::joule);
                //    dst[retval] = builder.build();
                //}
                //++retval;
                break;

            case EMI_VERSION_V2: {
                const auto md = dev->metadata_as<EMI_METADATA_V2>();
                auto c = md->Channels;

                for (USHORT i = 0; i < md->ChannelCount; ++i) {
                    if (retval < cnt) {
                        std::wstring n(c->ChannelName, c->ChannelNameSize);
                        builder.with_vendor(md->HardwareOEM)
                            .with_name(L"%s %hu/%s", md->HardwareModel,
                                md->HardwareRevision, n.c_str())
                            .with_id(L"EMI/%s/%hu", path.c_str(), i)
                            .with_type(power_type)
                            .with_editable_type(editable_type)
                            .produces(reading_type::floating_point)
                            .measured_in(reading_unit::watt)
                            .with_private_data(i);
                        dst[retval] = builder.build();
                    }
                    ++retval;

                    //if (retval < cnt) {
                    //    std::wstring n(c->ChannelName, c->ChannelNameSize);
                    //    builder.with_name(L"%s %hu/%s (accumulated energy)",
                    //            md->HardwareModel,
                    //            md->HardwareRevision,
                    //            n.c_str())
                    //        .with_id(L"EMI/%s/%hu/accumulated", path.c_str(), i)
                    //        .with_type(energy_type)
                    //        .with_editable_type(editable_type)
                    //        .produces(reading_type::floating_point)
                    //        .measured_in(reading_unit::joule);
                    //    dst[retval] = builder.build();
                    //}
                    //++retval;

                    c = EMI_CHANNEL_V2_NEXT_CHANNEL(c);
                }
            } break;
        }

        return true;
    });
#endif /* defined(_WIN32) */

    return retval;
}


#if defined(_WIN32)
/*
 * PWROWG_DETAIL_NAMESPACE::emi_sensor::emi_sensor
 */
PWROWG_DETAIL_NAMESPACE::emi_sensor::emi_sensor(
        _In_z_ const wchar_t *path,
        _In_ std::vector<channel_type>&& channels,
        _In_ const PWROWG_NAMESPACE::sample::source_type index)
    : _channels(std::move(channels)),
        _device(emi_device_factory::create(path)),
        _index(index) {
    if (this->_device == nullptr) {
        throw std::invalid_argument("A valid EMI device must be provided to a "
            "new EMI sensor.");
    }

    switch (this->version()) {
        case EMI_VERSION_V1: {
            // Channels are irrelevant for v1, allocate just one slot
            assert(this->_channels.empty());
            this->_last_energy.resize(1);
            this->_last_time.resize(1);
            this->_time_offset.resize(1);

            //auto md = this->_device->metadata_as<EMI_METADATA_V1>();
            //this->_unit = md->MeasurementUnit;

            // We need to sample the sensor once in order to obtain a starting
            // point that allows us to compute the difference between any two
            // samples requested by the user.
            EMI_MEASUREMENT_DATA_V1 m;
            this->sample(&m, sizeof(m));
            FILETIME t;
            ::GetSystemTimePreciseAsFileTime(&t);

            this->_last_energy.back() = m.AbsoluteEnergy;
            this->_last_time.back() = m.AbsoluteTime;
            this->_time_offset.back() = timestamp::from_file_time(t)
                - this->_last_time.back();
        } break;

        case EMI_VERSION_V2: {
            auto md = this->_device->metadata_as<EMI_METADATA_V2>();

            // As for v1, obtain the initial sample now.
            std::vector<std::uint8_t> m(this->buffer_size());
            this->sample(m.data(), m.size());
            FILETIME t;
            ::GetSystemTimePreciseAsFileTime(&t);

            this->_last_energy.reserve(this->_channels.size());
            this->_last_time.reserve(this->_channels.size());
            this->_time_offset.reserve(this->_channels.size());

            auto mm = reinterpret_cast<EMI_MEASUREMENT_DATA_V2 *>(m.data());
            for (auto c : this->_channels) {
                if (c > md->ChannelCount) {
                    throw std::invalid_argument("An invalid EMI channel was "
                        "specified.");
                }

                this->_last_energy.push_back(mm->ChannelData[c].AbsoluteEnergy);
                this->_last_time.push_back(mm->ChannelData[c].AbsoluteTime);
                this->_time_offset.push_back(timestamp::from_file_time(t)
                    - this->_last_time.back());
            }
        } break;

        default:
            throw std::logic_error("The specified version of the Energy "
                "Meter Interface is not supported by the implementation.");
    }
}


/*
 * PWROWG_DETAIL_NAMESPACE::emi_sensor::sample
 */
void PWROWG_DETAIL_NAMESPACE::emi_sensor::sample(
        _In_ const sensor_array_callback callback,
        _In_reads_(cnt) const sensor_description *sensors,
        _In_ const std::size_t cnt,
        _In_opt_ void *context) {
    assert(callback != nullptr);
    std::vector<std::uint8_t> data(0);

    switch (this->version()) {
        case EMI_VERSION_V1:
            data.resize(sizeof(EMI_MEASUREMENT_DATA_V1));
            this->sample(data.data(), data.size());
            this->evaluate(
                *reinterpret_cast<EMI_MEASUREMENT_DATA_V1 *>(data.data()),
                callback,
                sensors,
                cnt,
                context);
            break;

        case EMI_VERSION_V2:
            data.resize(sizeof(EMI_MEASUREMENT_DATA_V2)
                + this->_device->metadata_as<EMI_METADATA_V2>()->ChannelCount
                * sizeof(EMI_CHANNEL_MEASUREMENT_DATA));
            this->sample(data.data(), data.size());
            this->evaluate(
                *reinterpret_cast<EMI_MEASUREMENT_DATA_V2 *>(data.data()),
                callback,
                sensors,
                cnt,
                context);
            break;
    }
}


/*
 * PWROWG_DETAIL_NAMESPACE::emi_sensor::buffer_size
 */
std::size_t PWROWG_DETAIL_NAMESPACE::emi_sensor::buffer_size(void) const {
    switch (this->version()) {
        case EMI_VERSION_V1:
            return sizeof(EMI_MEASUREMENT_DATA_V1);

        case EMI_VERSION_V2:
            return sizeof(EMI_MEASUREMENT_DATA_V2)
                + this->_device->metadata_as<EMI_METADATA_V2>()->ChannelCount
                * sizeof(EMI_CHANNEL_MEASUREMENT_DATA);

        default:
            return 0;
    }
}


/*
 * PWROWG_DETAIL_NAMESPACE::emi_sensor::evaluate
 */
void PWROWG_DETAIL_NAMESPACE::emi_sensor::evaluate(
        _In_ const EMI_CHANNEL_MEASUREMENT_DATA& data,
        _In_ const sensor_array_callback callback,
        _In_reads_(cnt) const sensor_description *sensors,
        _In_ const std::size_t cnt,
        _In_opt_ void *context) {
    assert(callback != nullptr);
    assert(this->_last_energy.size() == 1);
    assert(this->_last_time.size() == 1);
    assert(this->_time_offset.size() == 1);

    auto de = data.AbsoluteEnergy - this->_last_energy.back();
    auto dt = data.AbsoluteTime - this->_last_time.back();
    this->_last_energy.back() = data.AbsoluteEnergy;
    this->_last_time.back() = data.AbsoluteTime;

    // The unit currently is always pWh. See EMIv2 evaluation for details.
    auto value = static_cast<float>(de) * 0.036f;
    value /= static_cast<float>(dt);
    auto time = data.AbsoluteTime - dt / 2 + this->_time_offset.back();

    PWROWG_NAMESPACE::sample s(this->_index, timestamp(time), value);
    callback(&s, 1, sensors, cnt, context);
}


/*
 * PWROWG_DETAIL_NAMESPACE::emi_sensor::evaluate
 */
void PWROWG_DETAIL_NAMESPACE::emi_sensor::evaluate(
        _In_ const EMI_MEASUREMENT_DATA_V2& data,
        _In_ const sensor_array_callback callback,
        _In_reads_(cnt) const sensor_description *sensors,
        _In_ const std::size_t cnt,
        _In_opt_ void *context) {
    assert(callback != nullptr);
    const auto md = this->_device->metadata_as<EMI_METADATA_V2>();
    assert(this->_channels.size() == md->ChannelCount);

    PWROWG_NAMESPACE::sample::source_type i = 0;

    for (auto c : this->_channels) {
        assert(this->_last_energy.size() > c);
        assert(this->_last_time.size() > c);
        assert(this->_time_offset.size() > c);

        auto de = data.ChannelData[c].AbsoluteEnergy - this->_last_energy[c];
        auto dt = data.ChannelData[c].AbsoluteTime - this->_last_time[c];
        this->_last_energy[c] = data.ChannelData[c].AbsoluteEnergy;
        this->_last_time[c] = data.ChannelData[c].AbsoluteTime;

        // The unit currently is always pWh.
        // de / dt [pWh / 100ns]
        // 1 [pW] = 10^-12 [W]
        // 100 [ns] = 10^-7 [s]
        // 1 [h] = 3.6 * 10^3 [s]
        // dt [100ns] = dt * 10^-7 [s]
        //            = (dt * 10^-7) / (3.6 * 10^3) [h]
        //            = (dt / 3.6) * 10^-10 [h]
        // de [pWh] / dt [100ns]
        // = (de * 10^-12 [Wh]) / ((dt / 3.6) * 10^-10 [h])
        // = (de / (dt / 3.6)) * 10^-12 [Wh] * 10^10 [1/h]
        // = (de / (dt / 3.6)) * 10^-2 [W]
        // = (de * (3.6 / dt)) * 10^-2 [W]
        // = 0.036 * de / dt [W]
        auto value = static_cast<float>(de) * 0.036f;
        value /= static_cast<float>(dt);
        auto time = data.ChannelData[c].AbsoluteTime - dt / 2
            + this->_time_offset[c];

        // TODO: filter out inactive channels.

        PWROWG_NAMESPACE::sample s(this->_index + i++, timestamp(time), value);
        callback(&s, 1, sensors, cnt, context);
    }
}


/*
 * PWROWG_DETAIL_NAMESPACE::emi_sensor::sample
 */
std::size_t PWROWG_DETAIL_NAMESPACE::emi_sensor::sample(
        _Out_writes_bytes_opt_(cnt) void *buffer,
        _In_ const std::size_t cnt) {
    DWORD retval = 0;

    if (!::DeviceIoControl(*this->_device,
            IOCTL_EMI_GET_MEASUREMENT,
            nullptr, 0,
            buffer, static_cast<ULONG>(cnt),
            &retval, 0)) {
        throw std::system_error(::GetLastError(), std::system_category());
    }

    return retval;
}
#endif /* defined(_WIN32) */

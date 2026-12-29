// <copyright file="sensor_selector_test.cpp" company="Visualisierungsinstitut der Universität Stuttgart">
// Copyright © 2026 Visualisierungsinstitut der Universität Stuttgart.
// Licensed under the MIT licence. See LICENCE file for details.
// </copyright>
// <author>Christoph Müller</author>

#include "pch.h"

#include <visus/pwrowg/sensor_selector.h>
#include <visus/pwrowg/marker_configuration.h>

#include <sensor_description_builder.h>


PWROWG_TEST_NAMESPACE_BEGIN

TEST_CLASS(sensor_selector_test) {

public:

    TEST_METHOD(test_conjunction) {
        const auto selection = sensor_selector::conjunction(
            sensor_selector::conjunction(
                sensor_selector::from_class(marker_configuration::id),
                sensor_selector::from_type(sensor_type::power)),
            sensor_selector::from_vendor(L"VISUS"));

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_class(marker_configuration::id)
                .with_type(sensor_type::power)
                .with_vendor(L"VISUS")
                .build();
            Assert::IsTrue(selection(desc), L"Selector accepts matching conjunction", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_class(marker_configuration::id)
                .with_type(sensor_type::voltage)
                .with_vendor(L"VISUS")
                .build();
            Assert::IsFalse(selection(desc), L"Selector rejects non-matching type", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_class(marker_configuration::id)
                .with_type(sensor_type::power)
                .with_vendor(L"NVIDIA")
                .build();
            Assert::IsFalse(selection(desc), L"Selector rejects non-matching vendor", LINE_INFO());
        }

        constexpr auto path = L"sensor_selector_test.test_conjunction.json";
        selection.save(path);
        const auto roundtrip = sensor_selector::from_json(path);

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_class(marker_configuration::id)
                .with_type(sensor_type::power)
                .with_vendor(L"VISUS")
                .build();
            Assert::IsTrue(selection(desc), L"Roundtrip accepts matching disjunction", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_class(marker_configuration::id)
                .with_type(sensor_type::voltage)
                .with_vendor(L"VISUS")
                .build();
            Assert::IsFalse(roundtrip(desc), L"Roundtrip rejects non-matching type", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_class(marker_configuration::id)
                .with_type(sensor_type::power)
                .with_vendor(L"NVIDIA")
                .build();
            Assert::IsFalse(roundtrip(desc), L"Roundtrip rejects non-matching vendor", LINE_INFO());
        }
    }

    TEST_METHOD(test_class) {
        const auto selection = sensor_selector::from_class(marker_configuration::id);

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_class(marker_configuration::id)
                .build();
            Assert::IsTrue(selection(desc), L"Selector accepts matching class", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_class(guid())
                .build();
            Assert::IsFalse(selection(desc), L"Selector rejects non-matching class", LINE_INFO());
        }

        constexpr auto path = L"sensor_selector_test.test_class.json";
        selection.save(path);
        const auto roundtrip = sensor_selector::from_json(path);

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_class(marker_configuration::id)
                .build();
            Assert::IsTrue(roundtrip(desc), L"Roundtrip accepts matching class", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_class(guid())
                .build();
            Assert::IsFalse(roundtrip(desc), L"Roundtrip rejects non-matching class", LINE_INFO());
        }
    }

    TEST_METHOD(test_disjunction) {
        const auto selection = sensor_selector::disjunction(
            sensor_selector::disjunction(
                sensor_selector::from_class(marker_configuration::id),
                sensor_selector::from_type(sensor_type::power)),
            sensor_selector::from_vendor(L"VISUS"));

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_class(marker_configuration::id)
                .with_type(sensor_type::power)
                .with_vendor(L"VISUS")
                .build();
            Assert::IsTrue(selection(desc), L"Selector accepts matching disjunction", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_class(guid())
                .with_type(sensor_type::voltage)
                .with_vendor(L"VISUS")
                .build();
            Assert::IsTrue(selection(desc), L"Selector accepts matching disjunction", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_class(marker_configuration::id)
                .with_type(sensor_type::voltage)
                .with_vendor(L"NVIDIA")
                .build();
            Assert::IsTrue(selection(desc), L"Selector accepts matching disjunction", LINE_INFO());
        }

        constexpr auto path = L"sensor_selector_test.test_disjunction.json";
        selection.save(path);
        const auto roundtrip = sensor_selector::from_json(path);

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_class(marker_configuration::id)
                .with_type(sensor_type::power)
                .with_vendor(L"VISUS")
                .build();
            Assert::IsTrue(roundtrip(desc), L"Roundtrip accepts matching disjunction", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_class(guid())
                .with_type(sensor_type::voltage)
                .with_vendor(L"VISUS")
                .build();
            Assert::IsTrue(roundtrip(desc), L"Roundtrip accepts matching disjunction", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_class(marker_configuration::id)
                .with_type(sensor_type::voltage)
                .with_vendor(L"NVIDIA")
                .build();
            Assert::IsTrue(roundtrip(desc), L"Roundtrip accepts matching disjunction", LINE_INFO());
        }
    }

    TEST_METHOD(test_id) {
        const auto selection = sensor_selector::from_id(L"testid");

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_id(L"testid")
                .build();
            Assert::IsTrue(selection(desc), L"Selector accepts matching ID", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_id(L"thetestid")
                .build();
            Assert::IsFalse(selection(desc), L"Selector rejects non-matching ID", LINE_INFO());
        }

        constexpr auto path = L"sensor_selector_test.test_id.json";
        selection.save(path);
        const auto roundtrip = sensor_selector::from_json(path);

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_id(L"testid")
                .build();
            Assert::IsTrue(roundtrip(desc), L"Roundtrip accepts matching ID", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_id(L"thetestid")
                .build();
            Assert::IsFalse(roundtrip(desc), L"Roundtrip rejects non-matching ID", LINE_INFO());
        }
    }

    TEST_METHOD(test_label) {
        const auto selection = sensor_selector::from_label(L".*label");

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_label(L"This is a label")
                .build();
            Assert::IsTrue(selection(desc), L"Selector accepts matching label", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_label(L"This is wrong")
                .build();
            Assert::IsFalse(selection(desc), L"Selector rejects non-matching label", LINE_INFO());
        }

        constexpr auto path = L"sensor_selector_test.test_label.json";
        selection.save(path);
        const auto roundtrip = sensor_selector::from_json(path);

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_label(L"This is a label")
                .build();
            Assert::IsTrue(roundtrip(desc), L"Roundtrip accepts matching label", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_label(L"This is wrong")
                .build();
            Assert::IsFalse(roundtrip(desc), L"Roundtrip rejects non-matching label", LINE_INFO());
        }
    }

    TEST_METHOD(test_path) {
        const auto selection = sensor_selector::from_path(L".*/crowbar/.*");

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_path(L"/crowbar/Gedübel")
                .build();
            Assert::IsTrue(selection(desc), L"Selector accepts matching path", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_path(L"/crowbar")
                .build();
            Assert::IsFalse(selection(desc), L"Selector rejects non-matching path", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .build();
            Assert::IsFalse(selection(desc), L"Selector rejects empty path", LINE_INFO());
        }

        constexpr auto path = L"sensor_selector_test.test_path.json";
        selection.save(path);
        const auto roundtrip = sensor_selector::from_json(path);

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_path(L"/crowbar/Gedübel")
                .build();
            Assert::IsTrue(roundtrip(desc), L"Roundtrip accepts matching path", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_path(L"/crowbar")
                .build();
            Assert::IsFalse(roundtrip(desc), L"Roundtrip rejects non-matching path", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .build();
            Assert::IsFalse(roundtrip(desc), L"Roundtrip rejects empty path", LINE_INFO());
        }
    }

    TEST_METHOD(test_name) {
        const auto selection = sensor_selector::from_name(L"Dübel");

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_name(L"Dübel")
                .build();
            Assert::IsTrue(selection(desc), L"Selector accepts matching name", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_name(L"Brechstange")
                .build();
            Assert::IsFalse(selection(desc), L"Selector rejects non-matching name", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .build();
            Assert::IsFalse(selection(desc), L"Selector rejects empty name", LINE_INFO());
        }

        constexpr auto path = L"sensor_selector_test.test_name.json";
        selection.save(path);
        const auto roundtrip = sensor_selector::from_json(path);

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_name(L"Dübel")
                .build();
            Assert::IsTrue(roundtrip(desc), L"Roundtrip accepts matching name", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_name(L"Brechstange")
                .build();
            Assert::IsFalse(roundtrip(desc), L"Roundtrip rejects non-matching name", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .build();
            Assert::IsFalse(roundtrip(desc), L"Roundtrip rejects empty name", LINE_INFO());
        }
    }

    TEST_METHOD(test_negation) {
        const auto selection = sensor_selector::negation(sensor_selector::from_name(L"Dübel"));

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_name(L"Dübel")
                .build();
            Assert::IsFalse(selection(desc), L"Selector rejects matching name", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_name(L"Brechstange")
                .build();
            Assert::IsTrue(selection(desc), L"Selector accepts non-matching name", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .build();
            Assert::IsTrue(selection(desc), L"Selector accepts empty name", LINE_INFO());
        }

        constexpr auto path = L"sensor_selector_test.test_negation.json";
        selection.save(path);
        const auto roundtrip = sensor_selector::from_json(path);

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_name(L"Dübel")
                .build();
            Assert::IsFalse(roundtrip(desc), L"Roundtrip rejects matching name", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_name(L"Brechstange")
                .build();
            Assert::IsTrue(roundtrip(desc), L"Roundtrip accepts non-matching name", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .build();
            Assert::IsTrue(roundtrip(desc), L"Roundtrip accepts empty name", LINE_INFO());
        }
    }

    TEST_METHOD(test_tree) {
        const auto selection = sensor_selector::conjunction(
            sensor_selector::conjunction(
                sensor_selector::from_type(sensor_type::software),
                sensor_selector::disjunction(
                    sensor_selector::from_vendor(L"AMD"),
                    sensor_selector::from_vendor(L"Intel"))),
                sensor_selector::negation(
                    sensor_selector::from_type(sensor_type::cpu)));

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_vendor(L"AMD")
                .with_type(sensor_type::software | sensor_type::gpu)
                .build();
            Assert::IsTrue(selection(desc), L"Selector accepts AMD GPU", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_vendor(L"Intel")
                .with_type(sensor_type::software | sensor_type::gpu)
                .build();
            Assert::IsTrue(selection(desc), L"Selector accepts Intel GPU", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_vendor(L"NVIDIA")
                .with_type(sensor_type::software | sensor_type::gpu)
                .build();
            Assert::IsFalse(selection(desc), L"Selector rejects NVIDIA GPU", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_vendor(L"AMD")
                .with_type(sensor_type::software | sensor_type::cpu)
                .build();
            Assert::IsFalse(selection(desc), L"Selector rejects AMD CPU", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_vendor(L"Intel")
                .with_type(sensor_type::software | sensor_type::cpu)
                .build();
            Assert::IsFalse(selection(desc), L"Selector rejects Intel CPU", LINE_INFO());
        }

        constexpr auto path = L"sensor_selector_test.test_tree.json";
        selection.save(path);
        const auto roundtrip = sensor_selector::from_json(path);

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_vendor(L"AMD")
                .with_type(sensor_type::software | sensor_type::gpu)
                .build();
            Assert::IsTrue(roundtrip(desc), L"Roundtrip accepts AMD GPU", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_vendor(L"Intel")
                .with_type(sensor_type::software | sensor_type::gpu)
                .build();
            Assert::IsTrue(roundtrip(desc), L"Roundtrip accepts Intel GPU", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_vendor(L"NVIDIA")
                .with_type(sensor_type::software | sensor_type::gpu)
                .build();
            Assert::IsFalse(roundtrip(desc), L"Roundtrip rejects NVIDIA GPU", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_vendor(L"AMD")
                .with_type(sensor_type::software | sensor_type::cpu)
                .build();
            Assert::IsFalse(roundtrip(desc), L"Roundtrip rejects AMD CPU", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_vendor(L"Intel")
                .with_type(sensor_type::software | sensor_type::cpu)
                .build();
            Assert::IsFalse(roundtrip(desc), L"Roundtrip rejects Intel CPU", LINE_INFO());
        }
    }

    TEST_METHOD(test_type) {
        const auto selection = sensor_selector::from_type(sensor_type::current);

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_type(sensor_type::current)
                .build();
            Assert::IsTrue(selection(desc), L"Selector accepts matching type", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_type(sensor_type::current | sensor_type::software)
                .build();
            Assert::IsTrue(selection(desc), L"Selector accepts matching type", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_type(sensor_type::software)
                .build();
            Assert::IsFalse(selection(desc), L"Selector rejects non-matching type", LINE_INFO());
        }

        constexpr auto path = L"sensor_selector_test.test_type.json";
        selection.save(path);
        const auto roundtrip = sensor_selector::from_json(path);

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_type(sensor_type::current)
                .build();
            Assert::IsTrue(roundtrip(desc), L"Roundtrip accepts matching type", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_type(sensor_type::current | sensor_type::software)
                .build();
            Assert::IsTrue(roundtrip(desc), L"Roundtrip accepts matching type", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_type(sensor_type::software)
                .build();
            Assert::IsFalse(roundtrip(desc), L"Roundtrip rejects non-matching type", LINE_INFO());
        }
    }

    TEST_METHOD(test_vendor) {
        const auto selection = sensor_selector::from_vendor(L"VIS.*");

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_vendor(L"VISUS")
                .build();
            Assert::IsTrue(selection(desc), L"Selector accepts matching vendor", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_vendor(L"VIS")
                .build();
            Assert::IsTrue(selection(desc), L"Selector accepts matching vendor", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_label(L"NVIDIA")
                .build();
            Assert::IsFalse(selection(desc), L"Selector rejects non-matching vendor", LINE_INFO());
        }

        constexpr auto path = L"sensor_selector_test.test_vendor.json";
        selection.save(path);
        const auto roundtrip = sensor_selector::from_json(path);

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_vendor(L"VISUS")
                .build();
            Assert::IsTrue(roundtrip(desc), L"Roundtrip accepts matching vendor", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_vendor(L"VIS")
                .build();
            Assert::IsTrue(roundtrip(desc), L"Roundtrip accepts matching vendor", LINE_INFO());
        }

        {
            const auto desc = detail::sensor_description_builder::create()
                .with_label(L"NVIDIA")
                .build();
            Assert::IsFalse(roundtrip(desc), L"Roundtrip rejects non-matching vendor", LINE_INFO());
        }
    }
};

PWROWG_TEST_NAMESPACE_END

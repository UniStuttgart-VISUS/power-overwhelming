// <copyright file="sensor_selector.cpp" company="Visualisierungsinstitut der Universität Stuttgart">
// Copyright © 2026 Visualisierungsinstitut der Universität Stuttgart.
// Licensed under the MIT licence. See LICENCE file for details.
// </copyright>
// <author>Christoph Müller</author>

#include "visus/pwrowg/sensor_selector.h"

#include <algorithm>
#include <cassert>
#include <functional>
#include <memory>
#include <regex>
#include <stdexcept>
#include <string>
#include <vector>

#include "visus/pwrowg/sensor_description.h"
#include "visus/pwrowg/convert_string.h"
#include "visus/pwrowg/trace.h"

#include "dispatch_list.h"
#include "json_serialiser.h"
#include "sensor_property_accessor.h"


PWROWG_DETAIL_NAMESPACE_BEGIN

/// <summary>
/// The interface of a node in the selection tree.
/// </summary>
struct sensor_selector_node {
    virtual ~sensor_selector_node(void) noexcept = default;
    virtual bool operator ()(_In_ const sensor_description& desc) const = 0;
};


/// <summary>
/// A selection node selects a specific sensor class by its GUID.
/// </summary>
struct sensor_selector_class_node final : public sensor_selector_node {
    guid clsid;
    inline explicit sensor_selector_class_node(_In_ const guid& clsid)
        : clsid(clsid) { }
    bool operator ()(_In_ const sensor_description& desc) const override;
};


/// <summary>
/// A selection node that requires all child nodes to accept the sensor.
/// </summary>
struct sensor_selector_conjunction_node final : public sensor_selector_node {
    std::vector<std::unique_ptr<sensor_selector_node>> conditions;
    bool operator ()(_In_ const sensor_description& desc) const override;
};


/// <summary>
/// A selection node that requires at least one child node to accept the sensor.
/// </summary>
struct sensor_selector_disjunction_node final : public sensor_selector_node {
    std::vector<std::unique_ptr<sensor_selector_node>> conditions;
    bool operator ()(_In_ const sensor_description& desc) const override;
};


/// <summary>
/// A selection node that negates the result of its child node.
/// </summary>
struct sensor_selector_negation_node final : public sensor_selector_node {
    std::unique_ptr<sensor_selector_node> condition;

    inline sensor_selector_negation_node(_Inout_ sensor_selector_node *& c)
            : condition(c) {
        c = nullptr;
    }

    bool operator ()(_In_ const sensor_description& desc) const override;
};


/// <summary>
/// A selection node that checks a specific sensor property against a regular
/// expression.
/// </summary>
struct sensor_selector_regex_node final : public sensor_selector_node {
    std::wstring pattern;
    const wchar_t *(*selector)(const sensor_description&);
    inline sensor_selector_regex_node(_In_z_ const wchar_t *regex,
            _In_ const decltype(sensor_selector_regex_node::selector)& selector)
        : pattern(regex), selector(selector) { }
    bool operator ()(_In_ const sensor_description& desc) const override;
};


/// <summary>
/// Creates a regex selection node for the given string property.
/// </summary>
template<sensor_property Property>
inline sensor_selector_regex_node *make_sensor_selector_regex_node(
        _In_z_ const wchar_t *regex) {
    typedef sensor_property_accessor<Property> accessor_type;

    if (regex == nullptr) {
        throw std::invalid_argument("A valid regular expression must be "
            "specified.");
    }

    return new sensor_selector_regex_node(regex, &accessor_type::get);
}


/// <summary>
/// A selection node that checks whether the sensor is of a specific type.
/// </summary>
struct sensor_selector_type_node final : public sensor_selector_node {
    PWROWG_NAMESPACE::sensor_type type;
    inline sensor_selector_type_node(_In_ const sensor_type type) noexcept
        : type(type) { }
    bool operator ()(_In_ const sensor_description& desc) const override;
};


/// <summary>
/// Specialisation for <see cref="sensor_selector_node" />, more specifically
/// all of its derived types. Note that the caller takes ownership of the
/// deserialised node, wherefore this deserialiser must only be used within
/// this translation unit to serialise and deserialise selectors.
/// </summary>
template<> struct json_serialiser<sensor_selector_node *, false, false> final {
    template<sensor_property... Properties>
    using property_list = dispatch_list<sensor_property, Properties...>;
    typedef property_list<
        sensor_property::id,
        sensor_property::label,
        sensor_property::name,
        sensor_property::path,
        sensor_property::vendor> string_properties;
    typedef sensor_selector_node *value_type;

    template<sensor_property P, sensor_property... Ps>
    static inline sensor_selector_regex_node *deserialise(
            _In_ const nlohmann::json& json,
            _In_ const property_list<P, Ps...>) {
        typedef sensor_property_accessor<P> accessor_type;

        auto it = json.find(accessor_type::name);
        if ((it != json.end()) && it->is_string()) {
            auto regex = json_deserialise<std::wstring>(*it);
            return new sensor_selector_regex_node(
                regex.c_str(),
                &accessor_type::get);
        }

        return deserialise(json, property_list<Ps...>());
    }

    static inline sensor_selector_regex_node *deserialise(
            _In_ const nlohmann::json& json,
            _In_ const property_list<>) noexcept {
        PWROWG_TRACE("No property matching any of the string properties was "
            "found in the JSON object during deserialisation.");
        return nullptr;
    }

    static inline value_type deserialise(_In_ const nlohmann::json& json) {
        {
            typedef sensor_property_accessor<sensor_property::sensor_class>
                accessor_type;
            typedef sensor_selector_class_node node_type;
            auto it = json.find(accessor_type::name);
            if ((it != json.end()) && it->is_string()) {
                auto clsid = guid::parse(it->get<std::string>().c_str());
                return new node_type(clsid);
            }
        }
        
        {
            typedef sensor_selector_conjunction_node node_type;
            auto it = json.find(u8"&&");
            if ((it != json.end()) && it->is_array()) {
                auto retval = std::make_unique<node_type>();
                for (auto& c : *it) {
                    retval->conditions.emplace_back(deserialise(c));
                }
                return retval.release();
            }
        }

        {
            typedef sensor_selector_disjunction_node node_type;
            auto it = json.find(u8"||");
            if ((it != json.end()) && it->is_array()) {
                auto retval = std::make_unique<node_type>();
                for (auto& c : *it) {
                    retval->conditions.emplace_back(deserialise(c));
                }
                return retval.release();
            }
        }

        {
            typedef sensor_selector_negation_node node_type;
            auto it = json.find(u8"!");
            if ((it != json.end()) && it->is_object()) {
                auto condition = deserialise(*it);
                return new node_type(condition);
            }
        }

        {
            typedef sensor_property_accessor<sensor_property::sensor_type>
                accessor_type;
            typedef sensor_selector_type_node node_type;
            auto it = json.find(accessor_type::name);
            if ((it != json.end()) && it->is_number()) {
                auto type = json_deserialise<sensor_type>(*it);
                return new node_type(type);
            }
        }

        {
            // String properties are handled by dispatching via their type.
            auto retval = deserialise(json, string_properties());
            if (retval != nullptr) {
                return retval;
            }
        }

        throw std::logic_error("An unknown selector node was encountered. This "
            "is a bug in the library. Contact the authors to have the node "
            "type added in the deserialiser.");
    }

    template<sensor_property P, sensor_property... Ps>
    static inline nlohmann::json serialise(
            _In_ const sensor_selector_regex_node& node,
            _In_ const property_list<P, Ps...>) {
        typedef sensor_property_accessor<P> accessor_type;

        if (node.selector == &accessor_type::get) {
            return nlohmann::json::object({
                { accessor_type::name, json_serialise(node.pattern) },
            });
        }

        return serialise(node, property_list<Ps...>());
    }

    static inline nlohmann::json serialise(
            _In_ const sensor_selector_regex_node& node,
            _In_ const property_list<>) noexcept {
        PWROWG_TRACE("No property matching property accessor for any of the "
            "declared string properties was found during sserialisation.");
        return nlohmann::json();
    }

    static inline nlohmann::json serialise(_In_ const value_type value) {
        assert(value != nullptr);

        {
            typedef sensor_property_accessor<sensor_property::sensor_class>
                accessor_type;
            typedef sensor_selector_class_node node_type;
            auto v = dynamic_cast<const node_type *>(value);
            if (v != nullptr) {
                return nlohmann::json::object({
                    { accessor_type::name, v->clsid.to_string<char>() },
                });
            }
        }

        {
            typedef sensor_selector_conjunction_node node_type;
            auto v = dynamic_cast<const node_type *>(value);
            if (v != nullptr) {
                auto conditions = nlohmann::json::array();

                for (auto& c : v->conditions) {
                    conditions.push_back(serialise(c.get()));
                }

                return nlohmann::json::object({
                    { u8"&&", conditions },
                });
            }
        }

        {
            typedef sensor_selector_disjunction_node node_type;
            auto v = dynamic_cast<const node_type *>(value);
            if (v != nullptr) {
                auto conditions = nlohmann::json::array();

                for (auto& c : v->conditions) {
                    conditions.push_back(serialise(c.get()));
                }

                return nlohmann::json::object({
                    { u8"||", conditions },
                });
            }
        }

        {
            typedef sensor_selector_negation_node node_type;
            auto v = dynamic_cast<const node_type *>(value);
            if (v != nullptr) {
                return nlohmann::json::object({
                    { u8"!", serialise(v->condition.get()) },
                });
            }
        }

        {
            typedef sensor_property_accessor<sensor_property::sensor_type>
                accessor_type;
            typedef sensor_selector_type_node node_type;
            auto v = dynamic_cast<const node_type *>(value);
            if (v != nullptr) {
                return nlohmann::json::object({
                    { accessor_type::name, json_serialise(v->type) },
                });
            }
        }

        {
            // Strings are serialised via dispatching through their name.
            typedef sensor_property_accessor<sensor_property::id>
                accessor_type;
            typedef sensor_selector_regex_node node_type;
            auto v = dynamic_cast<const node_type *>(value);
            if (v != nullptr) {
                auto retval = serialise(*v, string_properties());
                if (retval != nullptr) {
                    return retval;
                }
            }
        }

        throw std::logic_error("An unknown selector node was encountered. This "
            "is a bug in the library. Contact the authors to have the node "
            "type added in the serialiser.");
    }
};

PWROWG_DETAIL_NAMESPACE_END


/*
 * PWROWG_NAMESPACE::sensor_selector::conjunction
 */
PWROWG_NAMESPACE::sensor_selector
PWROWG_NAMESPACE::sensor_selector::conjunction(
        _Inout_ sensor_selector&& lhs,
        _Inout_ sensor_selector&& rhs) {
    if (lhs._root == nullptr) {
        throw std::invalid_argument("The left-hand-side selector must not be "
            "a valid selection. Make sure not to reuse selectors.");
    }
    if (rhs._root == nullptr) {
        throw std::invalid_argument("The right-hand-side selector must not be "
            "a valid selection. Make sure not to reuse selectors.");
    }

    auto l = dynamic_cast<detail::sensor_selector_conjunction_node *>(
        lhs._root);
    auto r = dynamic_cast<detail::sensor_selector_conjunction_node *>(
        rhs._root);

    if (l != nullptr) {
        // If the left-hand side is already a conjunction, we can just add the
        // right-hand side to it without creating a new node.
        l->conditions.emplace_back(rhs._root);
        rhs._root = nullptr;
        return std::move(lhs);

    } else if (r != nullptr) {
        // Likewise, if the right-hand side is a conjunction, reuse it.
        r->conditions.emplace_back(lhs._root);
        lhs._root = nullptr;
        return std::move(rhs);

    } else {
        // Otherwise, construct a conjunction that contains both nodes.
        auto retval = new detail::sensor_selector_conjunction_node();
        retval->conditions.emplace_back(lhs._root);
        lhs._root = nullptr;
        retval->conditions.emplace_back(rhs._root);
        rhs._root = nullptr;
        return retval;
    }
}


/*
 * PWROWG_NAMESPACE::sensor_selector::disjunction
 */
PWROWG_NAMESPACE::sensor_selector
PWROWG_NAMESPACE::sensor_selector::disjunction(
        _Inout_ sensor_selector&& lhs,
        _Inout_ sensor_selector&& rhs) {
    if (lhs._root == nullptr) {
        throw std::invalid_argument("The left-hand-side selector must not be "
            "a valid selection. Make sure not to reuse selectors.");
    }
    if (rhs._root == nullptr) {
        throw std::invalid_argument("The right-hand-side selector must not be "
            "a valid selection. Make sure not to reuse selectors.");
    }

    auto l = dynamic_cast<detail::sensor_selector_disjunction_node *>(
        lhs._root);
    auto r = dynamic_cast<detail::sensor_selector_disjunction_node *>(
        rhs._root);

    if (l != nullptr) {
        // If the left-hand side is already a disjunction, we can just add the
        // right-hand side to it without creating a new node.
        l->conditions.emplace_back(rhs._root);
        rhs._root = nullptr;
        return std::move(lhs);

    } else if (r != nullptr) {
        // Likewise, if the right-hand side is a disjunction, reuse it.
        r->conditions.emplace_back(lhs._root);
        lhs._root = nullptr;
        return std::move(rhs);

    } else {
        // Otherwise, construct a disjunction that contains both nodes.
        auto retval = new detail::sensor_selector_disjunction_node();
        retval->conditions.emplace_back(lhs._root);
        lhs._root = nullptr;
        retval->conditions.emplace_back(rhs._root);
        rhs._root = nullptr;
        return retval;
    }
}


/*
 * PWROWG_NAMESPACE::sensor_selector::from_class
 */
PWROWG_NAMESPACE::sensor_selector
PWROWG_NAMESPACE::sensor_selector::from_class(
        _In_ const guid& clsid) {
    return new detail::sensor_selector_class_node(clsid);
}


/*
 * PWROWG_NAMESPACE::sensor_selector::from_id
 */
PWROWG_NAMESPACE::sensor_selector
PWROWG_NAMESPACE::sensor_selector::from_id(_In_z_ const wchar_t *id) {
    return detail::make_sensor_selector_regex_node<sensor_property::id>(id);
}


/*
 * PWROWG_NAMESPACE::sensor_selector::from_json
 */
PWROWG_NAMESPACE::sensor_selector
PWROWG_NAMESPACE::sensor_selector::from_json(_In_z_ const wchar_t *path) {
    const auto json = detail::load_json(path);
    return detail::json_deserialise<detail::sensor_selector_node *>(json);
}


/*
 * PWROWG_NAMESPACE::sensor_selector::from_json
 */
PWROWG_NAMESPACE::sensor_selector
PWROWG_NAMESPACE::sensor_selector::from_json(_In_z_ const char *path) {
    const auto json = detail::load_json(path);
    return detail::json_deserialise<detail::sensor_selector_node *>(json);
}


/*
 * PWROWG_NAMESPACE::sensor_selector::from_label
 */
PWROWG_NAMESPACE::sensor_selector
PWROWG_NAMESPACE::sensor_selector::from_label(
        _In_z_ const wchar_t *label) {
    return detail::make_sensor_selector_regex_node<sensor_property::label>(
        label);
}


/*
 * PWROWG_NAMESPACE::sensor_selector::from_name
 */
PWROWG_NAMESPACE::sensor_selector
PWROWG_NAMESPACE::sensor_selector::from_name(
        _In_z_ const wchar_t *name) {
    return detail::make_sensor_selector_regex_node<sensor_property::name>(
        name);
}


/*
 * PWROWG_NAMESPACE::sensor_selector::from_path
 */
PWROWG_NAMESPACE::sensor_selector
PWROWG_NAMESPACE::sensor_selector::from_path(
        _In_z_ const wchar_t *path) {
    return detail::make_sensor_selector_regex_node<sensor_property::path>(
        path);
}


/*
 * PWROWG_NAMESPACE::sensor_selector::from_type
 */
PWROWG_NAMESPACE::sensor_selector
PWROWG_NAMESPACE::sensor_selector::from_type(
        _In_ const sensor_type type) {
    return new detail::sensor_selector_type_node(type);
}


/*
 * PWROWG_NAMESPACE::sensor_selector::from_vendor
 */
PWROWG_NAMESPACE::sensor_selector
PWROWG_NAMESPACE::sensor_selector::from_vendor(
        _In_z_ const wchar_t *vendor) {
    return detail::make_sensor_selector_regex_node<sensor_property::vendor>(
        vendor);
}


/*
 * PWROWG_NAMESPACE::sensor_selector::negation
 */
PWROWG_NAMESPACE::sensor_selector
PWROWG_NAMESPACE::sensor_selector::negation(
        _Inout_ sensor_selector&& selector) {
    assert(selector._root != nullptr);
    return new detail::sensor_selector_negation_node(selector._root);
}


/*
 * PWROWG_NAMESPACE::sensor_selector::save
 */
void PWROWG_NAMESPACE::sensor_selector::save(_In_z_ const wchar_t *path) const {
    auto json = (this->_root != nullptr)
        ? detail::json_serialise(this->_root)
        : nlohmann::json(nullptr);
    detail::save_json(json, path);
}


/*
 * PWROWG_NAMESPACE::sensor_selector::save
 */
void PWROWG_NAMESPACE::sensor_selector::save(_In_z_ const char *path) const {
    auto json = (this->_root != nullptr)
        ? detail::json_serialise(this->_root)
        : nlohmann::json(nullptr);
    detail::save_json(json, path);
}


/*
 * PWROWG_NAMESPACE::sensor_selector::operator =
 */
PWROWG_NAMESPACE::sensor_selector&
PWROWG_NAMESPACE::sensor_selector::operator =(
        _Inout_ sensor_selector&& rhs) noexcept {
    if (this != std::addressof(rhs)) {
        delete this->_root;
        this->_root = rhs._root;
        rhs._root = nullptr;
    }

    return *this;
}


/*
 * PWROWG_NAMESPACE::sensor_selector::operator ()
 */
bool PWROWG_NAMESPACE::sensor_selector::operator ()(
        _In_ const sensor_description& desc) const {
    if (this->_root == nullptr) {
        PWROWG_TRACE(_T("Accepting all sensors as the selection tree is ")
            _T("empty."));
        return true;
    }

    return this->_root->operator ()(desc);
}


/*
 * PWROWG_DETAIL_NAMESPACE::sensor_selector_class_node::operator ()
 */
bool PWROWG_DETAIL_NAMESPACE::sensor_selector_class_node::operator ()(
        _In_ const sensor_description& desc) const {
    return (desc.sensor_class() == this->clsid);
}


/*
 * PWROWG_DETAIL_NAMESPACE::sensor_selector_conjunction_node::operator ()
 */
bool PWROWG_DETAIL_NAMESPACE::sensor_selector_conjunction_node::operator ()(
        _In_ const sensor_description& desc) const {
    return std::all_of(
        this->conditions.cbegin(),
        this->conditions.cend(),
        [&desc](const std::unique_ptr<sensor_selector_node>& c) {
            assert(c != nullptr);
            return c->operator ()(desc);
        });
}


/*
 * PWROWG_DETAIL_NAMESPACE::sensor_selector_disjunction_node::operator ()
 */
bool PWROWG_DETAIL_NAMESPACE::sensor_selector_disjunction_node::operator ()(
        _In_ const sensor_description& desc) const {
    return std::any_of(
        this->conditions.cbegin(),
        this->conditions.cend(),
        [&desc](const std::unique_ptr<sensor_selector_node>& c) {
            assert(c != nullptr);
            return c->operator ()(desc);
        });
}


/*
 * PWROWG_DETAIL_NAMESPACE::sensor_selector_negation_node::operator ()
 */
bool PWROWG_DETAIL_NAMESPACE::sensor_selector_negation_node::operator ()(
        _In_ const sensor_description& desc) const {
    assert(this->condition != nullptr);
    return !this->condition->operator ()(desc);
}


/*
 * PWROWG_DETAIL_NAMESPACE::sensor_selector_type_node::operator ()
 */
bool PWROWG_DETAIL_NAMESPACE::sensor_selector_type_node::operator ()(
        _In_ const sensor_description& desc) const {
    return desc.is_sensor_type(this->type);
}


/*
 * PWROWG_DETAIL_NAMESPACE::sensor_selector_regex_node::operator ()
 */
bool PWROWG_DETAIL_NAMESPACE::sensor_selector_regex_node::operator ()(
        _In_ const sensor_description& desc) const {
    static constexpr auto flags = std::regex_constants::ECMAScript;
    std::wregex regex(this->pattern, flags);

    const auto value = this->selector(desc);
    return ((value != nullptr) && std::regex_match(value, regex));
}

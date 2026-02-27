#ifndef __SEMA_TYPE_HPP__
#define __SEMA_TYPE_HPP__

#include <memory>
#include <string>
#include <vector>

namespace eta {

class IType {
  public:
    virtual ~IType() = default;

    // Convert this type to a string
    virtual std::string to_string() const = 0;
    // Check that this type is equivalent to type `other`
    virtual bool equals(const IType &other) const = 0;
    // Clone this type, creating a new `unique_ptr` to it
    virtual std::unique_ptr<IType> clone() const = 0;
    // Unify this type with another type, resolving `Any` to the first non-`Any`
    // it encounters
    virtual std::unique_ptr<IType> unify(const IType &other) const;
};

class Unit : public IType {
  public:
    std::string to_string() const override;
    bool equals(const IType &other) const override;
    std::unique_ptr<IType> clone() const override;

    // Factory method for creating a new `unique_ptr` of a `Unit`
    static std::unique_ptr<Unit> make();
};

class Void : public IType {
  public:
    std::string to_string() const override;
    bool equals(const IType &other) const override;
    std::unique_ptr<IType> clone() const override;

    // Factory method for creating a new `unique_ptr` of a `Void`
    static std::unique_ptr<Void> make();
};

class Int : public IType {
  public:
    std::string to_string() const override;
    bool equals(const IType &other) const override;
    std::unique_ptr<IType> clone() const override;

    // Factory method for creating a new `unique_ptr` of an `Int`
    static std::unique_ptr<Int> make();
};

class Bool : public IType {
  public:
    std::string to_string() const override;
    bool equals(const IType &other) const override;
    std::unique_ptr<IType> clone() const override;

    // Factory method for creating a new `unique_ptr` of a `Bool`
    static std::unique_ptr<Bool> make();
};

class Array : public IType {
    std::unique_ptr<IType> element_type_;

    Array(std::unique_ptr<IType> element_type);

  public:
    std::string to_string() const override;
    bool equals(const IType &other) const override;
    std::unique_ptr<IType> clone() const override;
    std::unique_ptr<IType> unify(const IType &other) const override;

    const IType *element_type() const;

    // Factory method for creating a new `unique_ptr` of an `Array`
    static std::unique_ptr<Array> make(std::unique_ptr<IType> element_type);
};

class Any : public IType {
  public:
    std::string to_string() const override;
    bool equals(const IType &other) const override;
    std::unique_ptr<IType> clone() const override;
    std::unique_ptr<IType> unify(const IType &other) const override;

    // Factory method for creating a new `unique_ptr` of an `Any`
    static std::unique_ptr<Any> make();
};

class Tuple : public IType {
    std::vector<std::unique_ptr<IType>> element_types_;

    Tuple(std::vector<std::unique_ptr<IType>> element_types);

  public:
    std::string to_string() const override;
    bool equals(const IType &other) const override;
    std::unique_ptr<IType> clone() const override;

    const std::vector<std::unique_ptr<IType>> *element_types() const;

    // Factory method for creating a new `unique_ptr` of a `Tuple`
    static std::unique_ptr<Tuple>
    make(std::vector<std::unique_ptr<IType>> element_types);
};

class Function : public IType {
    std::vector<std::unique_ptr<IType>> param_types_;
    std::unique_ptr<IType> return_type_;

    Function(std::vector<std::unique_ptr<IType>> param_types,
             std::unique_ptr<IType> return_type);

  public:
    std::string to_string() const override;
    bool equals(const IType &other) const override;
    std::unique_ptr<IType> clone() const override;

    const std::vector<std::unique_ptr<IType>> *param_types() const;
    const IType *return_type() const;

    // Factory method for creating a new `unique_ptr` of a `Function`
    static std::unique_ptr<Function>
    make(std::vector<std::unique_ptr<IType>> param_types,
         std::unique_ptr<IType> return_type);
};

} // namespace eta
#endif

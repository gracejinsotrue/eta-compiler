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
    virtual bool equals(const IType &other) const = 0;
    virtual std::unique_ptr<IType> clone() const = 0;
    virtual std::unique_ptr<IType> unify(const IType &other) const;
};

class Unit : public IType {
  public:
    std::string to_string() const override;
    bool equals(const IType &other) const override;
    std::unique_ptr<IType> clone() const override;

    static std::unique_ptr<Unit> make();
};

class Void : public IType {
  public:
    std::string to_string() const override;
    bool equals(const IType &other) const override;
    std::unique_ptr<IType> clone() const override;

    static std::unique_ptr<Void> make();
};

class Int : public IType {
  public:
    std::string to_string() const override;
    bool equals(const IType &other) const override;
    std::unique_ptr<IType> clone() const override;

    static std::unique_ptr<Int> make();
};

class Bool : public IType {
  public:
    std::string to_string() const override;
    bool equals(const IType &other) const override;
    std::unique_ptr<IType> clone() const override;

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

    // bool is_compatible(const Type &other) const;
    // static Type resolve_compatible(const Type &t1, const Type &t2);

    static std::unique_ptr<Array> make(std::unique_ptr<IType> element_type);
};

class Any : public IType {
  public:
    std::string to_string() const override;
    bool equals(const IType &other) const override;
    std::unique_ptr<IType> clone() const override;
    std::unique_ptr<IType> unify(const IType &other) const override;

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

    static std::unique_ptr<Function>
    make(std::vector<std::unique_ptr<IType>> param_types,
         std::unique_ptr<IType> return_type);
};

} // namespace eta
#endif

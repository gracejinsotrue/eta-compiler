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
    virtual bool equals(const IType *other) const = 0;
};

class Unit : IType {
  public:
    std::string to_string() const override;
    bool equals(const IType *other) const override;
};

class Void : IType {
  public:
    std::string to_string() const override;
    bool equals(const IType *other) const override;
};

class Int : IType {
  public:
    std::string to_string() const override;
    bool equals(const IType *other) const override;
};

class Bool : IType {
  public:
    std::string to_string() const override;
    bool equals(const IType *other) const override;
};

class Array : IType {
    std::unique_ptr<IType> element_type_;

  public:
    Array(std::unique_ptr<IType> element_type);

    std::string to_string() const override;
    bool equals(const IType *other) const override;

    const IType *element_type() const;
};

class Tuple : IType {
    std::vector<std::unique_ptr<IType>> element_types_;

  public:
    Tuple(std::vector<std::unique_ptr<IType>> element_types);

    std::string to_string() const override;
    bool equals(const IType *other) const override;

    const std::vector<std::unique_ptr<IType>> *element_types() const;
};

class Function : IType {
    std::vector<std::unique_ptr<IType>> param_types_;
    std::unique_ptr<IType> return_type_;

  public:
    Function(std::vector<std::unique_ptr<IType>> param_types,
             std::unique_ptr<IType> return_type);

    std::string to_string() const override;
    bool equals(const IType *other) const override;

    const std::vector<std::unique_ptr<IType>> *param_types() const;
    const IType *return_type() const;
};

} // namespace eta
#endif

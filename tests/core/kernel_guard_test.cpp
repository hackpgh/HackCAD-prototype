// No exception leaves the kernel adapter, and no faulty shape (A-KERN-1 K2, K3).
#include "core/kernel/inside.h"

#include <new>

#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRep_Builder.hxx>
#include <Standard_ConstructionError.hxx>
#include <TopoDS_Shell.hxx>
#include <TopoDS_Solid.hxx>
#include <gp_Pln.hxx>

#include <gtest/gtest.h>

using namespace kernel;

TEST(kernel_guard, exceptions_become_failures) {
    const auto from_kernel =
        guarded([]() -> Result<int> { throw Standard_ConstructionError("no such circle"); });
    ASSERT_FALSE(from_kernel);
    EXPECT_EQ(from_kernel.failure().error, Error::kernel_failure);
    EXPECT_NE(from_kernel.failure().reason.find("no such circle"), std::string::npos);

    const auto from_memory = guarded([]() -> Result<int> { throw std::bad_alloc(); });
    ASSERT_FALSE(from_memory);
    EXPECT_EQ(from_memory.failure().error, Error::kernel_failure);

    const auto unknown = guarded([]() -> Result<int> { throw 7; });
    ASSERT_FALSE(unknown);
    EXPECT_FALSE(unknown.failure().reason.empty());

    EXPECT_EQ(*guarded([]() -> Result<int> { return 7; }), 7);
}

TEST(kernel_guard, a_shape_that_fails_the_check_is_an_error) {
    // A solid with one face only: nothing closes it.
    BRep_Builder builder;
    TopoDS_Shell shell;
    builder.MakeShell(shell);
    builder.Add(shell, BRepBuilderAPI_MakeFace(gp_Pln(), 0, 10, 0, 10).Face());
    TopoDS_Solid solid;
    builder.MakeSolid(solid);
    builder.Add(solid, shell);
    const auto open = checked(solid);
    ASSERT_FALSE(open);
    EXPECT_EQ(open.failure().error, Error::kernel_failure);

    EXPECT_FALSE(checked(TopoDS_Shape()));
    EXPECT_TRUE(checked(BRepPrimAPI_MakeBox(1, 1, 1).Shape()));
}

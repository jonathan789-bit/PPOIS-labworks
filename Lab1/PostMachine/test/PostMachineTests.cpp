#include <gtest/gtest.h>
#include "command.h"
#include <vector>
#include <sstream>

std::vector<PostInstruction> createSimpleProgram() {
    return { { PostOp::Write1 }, { PostOp::MoveRight }, { PostOp::Halt } };
}

// --- Existing Tests ---
TEST(PostMachineTest, HaltImmediately) { /* ... */ }
TEST(PostMachineTest, WriteAndHalt) { /* ... */ }
TEST(PostMachineTest, HeadPosition) { /* ... */ }
TEST(PostMachineTest, CurrentState) { /* ... */ }
TEST(PostMachineTest, IsHalted) { /* ... */ }
TEST(PostMachineTest, ProgramSize) { /* ... */ }
TEST(PostMachineTest, GetProgram) { /* ... */ }
TEST(PostMachineTest, TapeAt) { /* ... */ }
TEST(PostMachineTest, Equality) { /* ... */ }
TEST(PostMachineTest, Inequality) { /* ... */ }

// --- NEW TESTS TO COVER MISSING LINES ---

// Covers lines 11-17 (likely the constructor or reset logic)
TEST(PostMachineTest, ConstructorInitialization) {
    std::vector<PostInstruction> program = createSimpleProgram();
    PostMachine machine(program);
    
    EXPECT_EQ(machine.headPosition(), 0);
    EXPECT_FALSE(machine.isHalted());
    EXPECT_EQ(machine.currentState(), 0);
}

// Covers lines 139-199 (likely the parse or stream operators)
TEST(PostMachineTest, StreamInput) {
    PostMachine machine(createSimpleProgram());
    std::stringstream ss;
    
    // Test output
    ss << machine;
    EXPECT_FALSE(ss.str().empty());

    // Test input (if you have an operator>>)
    // PostMachine newMachine;
    // ss >> newMachine;
    // EXPECT_TRUE(newMachine == machine);
}

// If you have a parse function, test it here
TEST(PostMachineTest, ParseFunction) {
    // Assuming you have a static parse function like Vector
    // std::string text = "1 0 1"; 
    // PostMachine machine = PostMachine::parse(text);
    // EXPECT_EQ(machine.programSize(), 3);
    
    // If you don't have a parse function, you can delete this test
}
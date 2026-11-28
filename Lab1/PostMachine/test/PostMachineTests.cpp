#include <gtest/gtest.h>
#include "command.h"
#include <vector>
#include <sstream>

// Helper to create a simple program
std::vector<PostInstruction> createSimpleProgram() {
    return {
        { PostOp::Write1 },
        { PostOp::MoveRight },
        { PostOp::Halt }
    };
}

// --- Core Execution ---
TEST(PostMachineTest, HaltImmediately) {
    std::vector<PostInstruction> program = { { PostOp::Halt } };
    PostMachine machine(program);
    auto result = machine.run(100);
    
    EXPECT_TRUE(result.halted);
    EXPECT_EQ(result.steps, 1);
}

TEST(PostMachineTest, WriteAndHalt) {
    std::vector<PostInstruction> program = { { PostOp::Write1 }, { PostOp::Halt } };
    PostMachine machine(program);
    auto result = machine.run(100);
    
    EXPECT_TRUE(result.halted);
    EXPECT_EQ(result.steps, 2);
}

// --- State Inspection Functions ---
TEST(PostMachineTest, HeadPosition) {
    PostMachine machine(createSimpleProgram());
    EXPECT_EQ(machine.headPosition(), 0);
    
    machine.step();
    EXPECT_EQ(machine.headPosition(), 0); 
    
    machine.step();
    EXPECT_EQ(machine.headPosition(), 1); 
}

TEST(PostMachineTest, CurrentState) {
    PostMachine machine(createSimpleProgram());
    EXPECT_EQ(machine.currentState(), 0); 
}

TEST(PostMachineTest, IsHalted) {
    PostMachine machine(createSimpleProgram());
    EXPECT_FALSE(machine.isHalted());
    
    machine.run(100);
    EXPECT_TRUE(machine.isHalted());
}

TEST(PostMachineTest, ProgramSize) {
    PostMachine machine(createSimpleProgram());
    EXPECT_EQ(machine.programSize(), 3);
}

TEST(PostMachineTest, GetProgram) {
    auto program = createSimpleProgram();
    PostMachine machine(program);
    
    auto retrievedProgram = machine.program();
    EXPECT_EQ(retrievedProgram.size(), program.size());
    EXPECT_EQ(retrievedProgram[0].op, program[0].op);
}

TEST(PostMachineTest, TapeAt) {
    PostMachine machine(createSimpleProgram());
    
    machine.step(); // Write1
    EXPECT_EQ(machine.tapeAt(0), 1); 
    EXPECT_EQ(machine.tapeAt(1), 0); 
}

// --- Equality Operators ---
TEST(PostMachineTest, Equality) {
    PostMachine machine1(createSimpleProgram());
    PostMachine machine2(createSimpleProgram());
    
    EXPECT_TRUE(machine1 == machine2);
    EXPECT_FALSE(machine1 != machine2);
}

TEST(PostMachineTest, Inequality) {
    PostMachine machine1(createSimpleProgram());
    PostMachine machine2({ { PostOp::Halt } }); 
    
    EXPECT_FALSE(machine1 == machine2);
    EXPECT_TRUE(machine1 != machine2);
}

// --- Stream Operators ---
TEST(PostMachineTest, StreamOutput) {
    PostMachine machine(createSimpleProgram());
    std::ostringstream out;
    out << machine;
    
    EXPECT_FALSE(out.str().empty());
}
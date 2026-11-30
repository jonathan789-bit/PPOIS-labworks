#include <gtest/gtest.h>

#include "command.h"

#include <cstdint>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

std::vector<PostInstruction> writeMoveProgram() {
    return { PostInstruction::write1(), PostInstruction::right(),
             PostInstruction::write1(), PostInstruction::halt() };
}

} // namespace

// --- Instruction factory helpers ---
TEST(PostInstructionTest, FactoryHelpersCreateEachOperation) {
    EXPECT_EQ(PostInstruction::write0().op, PostOp::Write0);
    EXPECT_EQ(PostInstruction::write1().op, PostOp::Write1);
    EXPECT_EQ(PostInstruction::left().op, PostOp::MoveLeft);
    EXPECT_EQ(PostInstruction::right().op, PostOp::MoveRight);
    EXPECT_EQ(PostInstruction::halt().op, PostOp::Halt);
    EXPECT_EQ(PostInstruction::jumpIfZero(3).op, PostOp::JumpIfZero);
    EXPECT_EQ(PostInstruction::jumpIfZero(3).target, 3u);
    EXPECT_EQ(PostInstruction::jumpIfOne(2).op, PostOp::JumpIfOne);
    EXPECT_EQ(PostInstruction::jumpIfOne(2).target, 2u);
}

// --- Construction and validation ---
TEST(PostMachineTest, ConstructorAcceptsValidProgram) {
    PostMachine machine(writeMoveProgram());
    EXPECT_EQ(machine.programSize(), 4u);
    EXPECT_EQ(machine.currentState(), 0u);
    EXPECT_EQ(machine.headPosition(), 0);
    EXPECT_FALSE(machine.isHalted());
}

TEST(PostMachineTest, ConstructorAllowsJumpTargetAtProgramEnd) {
    PostMachine machine({ PostInstruction::jumpIfZero(1) });
    EXPECT_EQ(machine.programSize(), 1u);
}

TEST(PostMachineTest, ConstructorRejectsJumpTargetOutsideProgram) {
    EXPECT_THROW(PostMachine({ PostInstruction::jumpIfZero(5) }),
                 std::invalid_argument);
}

TEST(PostMachineTest, ProgramAccessor) {
    PostMachine machine(writeMoveProgram());
    EXPECT_EQ(machine.program().size(), 4u);
    EXPECT_EQ(machine.program()[0].op, PostOp::Write1);
    EXPECT_EQ(machine.program()[1].op, PostOp::MoveRight);
}

// --- Single steps ---
TEST(PostMachineTest, EmptyProgramHaltsImmediately) {
    PostMachine machine;
    EXPECT_EQ(machine.programSize(), 0u);
    EXPECT_TRUE(machine.step());
    EXPECT_TRUE(machine.isHalted());
    EXPECT_TRUE(machine.step()); // stays halted
}

TEST(PostMachineTest, HaltInstructionStopsTheMachine) {
    PostMachine machine({ PostInstruction::halt() });
    EXPECT_TRUE(machine.step());
    EXPECT_TRUE(machine.isHalted());
}

TEST(PostMachineTest, WriteAndMoveInstructions) {
    PostMachine machine({ PostInstruction::write1(), PostInstruction::right(),
                          PostInstruction::write0() });
    EXPECT_FALSE(machine.step()); // WRITE1 at cell 0
    EXPECT_TRUE(machine.tapeAt(0));
    EXPECT_EQ(machine.currentState(), 1u);
    EXPECT_FALSE(machine.step()); // RIGHT
    EXPECT_EQ(machine.headPosition(), 1);
    machine.step();               // WRITE0 at cell 1
    EXPECT_FALSE(machine.tapeAt(1));
    EXPECT_TRUE(machine.isHalted()); // fell off the program end
}

TEST(PostMachineTest, MoveLeftChangesHead) {
    PostMachine machine({ PostInstruction::right(), PostInstruction::left() });
    machine.step();
    EXPECT_EQ(machine.headPosition(), 1);
    machine.step();
    EXPECT_EQ(machine.headPosition(), 0);
}

TEST(PostMachineTest, JumpIfZeroTakenOnZeroCell) {
    PostMachine machine({ PostInstruction::jumpIfZero(1), PostInstruction::halt() });
    machine.step(); // cell 0 is zero -> jump to 1
    EXPECT_EQ(machine.currentState(), 1u);
}

TEST(PostMachineTest, JumpIfZeroNotTakenOnOneCell) {
    PostMachine machine({ PostInstruction::write1(),
                          PostInstruction::jumpIfZero(0) });
    machine.step(); // WRITE1 at cell 0
    machine.step(); // reads 1 -> falls through to 2 == program size
    EXPECT_EQ(machine.currentState(), 2u);
    EXPECT_TRUE(machine.isHalted());
}

TEST(PostMachineTest, JumpIfOneTakenOnOneCell) {
    PostMachine machine({ PostInstruction::write1(),
                          PostInstruction::jumpIfOne(2) });
    machine.step(); // WRITE1 at cell 0
    machine.step(); // reads 1 -> jump to 2 == program size
    EXPECT_EQ(machine.currentState(), 2u);
    EXPECT_TRUE(machine.isHalted());
}

TEST(PostMachineTest, JumpIfOneNotTakenOnZeroCell) {
    PostMachine machine({ PostInstruction::jumpIfOne(0) });
    machine.step(); // cell 0 is zero -> fall through to 1 == program size
    EXPECT_EQ(machine.currentState(), 1u);
    EXPECT_TRUE(machine.isHalted());
}

// --- Running with a step limit ---
TEST(PostMachineTest, RunHaltsWithinStepLimit) {
    PostMachine machine(writeMoveProgram());
    auto result = machine.run(100);
    EXPECT_TRUE(result.halted);
    EXPECT_EQ(result.steps, 4u);
}

TEST(PostMachineTest, RunStopsAtStepLimit) {
    PostMachine machine({ PostInstruction::jumpIfZero(0) }); // endless loop
    auto result = machine.run(5);
    EXPECT_FALSE(result.halted);
    EXPECT_EQ(result.steps, 5u);
}

TEST(PostMachineTest, RunOnHaltedMachineExecutesNothing) {
    PostMachine machine({ PostInstruction::halt() });
    machine.step();
    auto result = machine.run(10);
    EXPECT_TRUE(result.halted);
    EXPECT_EQ(result.steps, 0u);
}

// --- Tape access ---
TEST(PostMachineTest, TapeStartsAllZero) {
    PostMachine machine;
    EXPECT_FALSE(machine.tapeAt(0));
    EXPECT_FALSE(machine.tapeAt(-5));
    EXPECT_FALSE(machine.tapeAt(12345));
}

TEST(PostMachineTest, SetTapeAtWritesAndClears) {
    PostMachine machine;
    machine.setTapeAt(3, true);
    EXPECT_TRUE(machine.tapeAt(3));
    machine.setTapeAt(3, false);
    EXPECT_FALSE(machine.tapeAt(3));
    machine.setTapeAt(7, false); // clearing an absent cell is a no-op
    EXPECT_FALSE(machine.tapeAt(7));
}

// --- Equality ---
TEST(PostMachineTest, EqualMachinesCompareEqual) {
    PostMachine a(writeMoveProgram());
    PostMachine b(writeMoveProgram());
    EXPECT_TRUE(a == b);
    EXPECT_FALSE(a != b);
}

TEST(PostMachineTest, DifferentTapeComparesUnequal) {
    PostMachine a(writeMoveProgram());
    PostMachine b(writeMoveProgram());
    b.setTapeAt(0, true);
    EXPECT_FALSE(a == b);
    EXPECT_TRUE(a != b);
}

TEST(PostMachineTest, DifferentProgramComparesUnequal) {
    PostMachine a(writeMoveProgram());
    PostMachine b({ PostInstruction::halt() });
    EXPECT_FALSE(a == b);
    EXPECT_TRUE(a != b);
}

// --- Stream output ---
TEST(PostMachineTest, StreamOutputUsesDocumentedFormat) {
    PostMachine machine({ PostInstruction::write1(),
                          PostInstruction::jumpIfZero(0),
                          PostInstruction::halt() });
    machine.step(); // writes 1 at cell 0
    std::ostringstream out;
    out << machine;
    EXPECT_EQ(out.str(),
        "POSTMACHINE 1\n"
        "HEAD 0\n"
        "STATE 1\n"
        "HALTED 0\n"
        "TAPE 1\n"
        "0 1\n"
        "PROGRAM 3\n"
        "WRITE1\n"
        "JZ 0\n"
        "HALT\n");
}

TEST(PostMachineTest, StreamOutputCoversEveryOpName) {
    PostMachine machine({ PostInstruction::write0(), PostInstruction::left(),
                          PostInstruction::right(),
                          PostInstruction::jumpIfOne(0),
                          PostInstruction::halt() });
    std::ostringstream out;
    out << machine;
    EXPECT_NE(out.str().find("WRITE0"), std::string::npos);
    EXPECT_NE(out.str().find("LEFT"), std::string::npos);
    EXPECT_NE(out.str().find("RIGHT"), std::string::npos);
    EXPECT_NE(out.str().find("J1 0"), std::string::npos);
    EXPECT_NE(out.str().find("HALT"), std::string::npos);
}

// --- Stream input ---
TEST(PostMachineTest, StreamRoundTripRestoresTheMachine) {
    PostMachine original(writeMoveProgram());
    original.step();
    original.setTapeAt(5, true);
    std::ostringstream out;
    out << original;
    std::istringstream in(out.str());
    PostMachine loaded;
    in >> loaded;
    EXPECT_FALSE(in.fail());
    EXPECT_EQ(loaded, original);
}

TEST(PostMachineTest, StreamInputRejectsBadHeader) {
    std::istringstream in("NOTAMACHINE 1\nHEAD 0\n");
    PostMachine machine;
    in >> machine;
    EXPECT_TRUE(in.fail());
}

TEST(PostMachineTest, StreamInputRejectsWrongVersion) {
    std::istringstream in(
        "POSTMACHINE 2\nHEAD 0\nSTATE 0\nHALTED 0\nTAPE 0\nPROGRAM 0\n");
    PostMachine machine;
    in >> machine;
    EXPECT_TRUE(in.fail());
}

TEST(PostMachineTest, StreamInputRejectsBadHeadTag) {
    std::istringstream in(
        "POSTMACHINE 1\nFOO 0\nSTATE 0\nHALTED 0\nTAPE 0\nPROGRAM 0\n");
    PostMachine machine;
    in >> machine;
    EXPECT_TRUE(in.fail());
}

TEST(PostMachineTest, StreamInputRejectsBadHaltedValue) {
    std::istringstream in(
        "POSTMACHINE 1\nHEAD 0\nSTATE 0\nHALTED 2\nTAPE 0\nPROGRAM 0\n");
    PostMachine machine;
    in >> machine;
    EXPECT_TRUE(in.fail());
}

TEST(PostMachineTest, StreamInputRejectsBadTapeTag) {
    std::istringstream in(
        "POSTMACHINE 1\nHEAD 0\nSTATE 0\nHALTED 0\nFOO 0\n");
    PostMachine machine;
    in >> machine;
    EXPECT_TRUE(in.fail());
}

TEST(PostMachineTest, StreamInputRejectsBadTapeBit) {
    std::istringstream in(
        "POSTMACHINE 1\nHEAD 0\nSTATE 0\nHALTED 0\nTAPE 1\n0 2\n");
    PostMachine machine;
    in >> machine;
    EXPECT_TRUE(in.fail());
}

TEST(PostMachineTest, StreamInputAcceptsZeroTapeBit) {
    std::istringstream in(
        "POSTMACHINE 1\nHEAD 0\nSTATE 0\nHALTED 0\nTAPE 1\n4 0\nPROGRAM 0\n");
    PostMachine machine;
    in >> machine;
    EXPECT_FALSE(in.fail());
    EXPECT_FALSE(machine.tapeAt(4));
}

TEST(PostMachineTest, StreamInputRejectsBadProgramTag) {
    std::istringstream in(
        "POSTMACHINE 1\nHEAD 0\nSTATE 0\nHALTED 0\nTAPE 0\nFOO 0\n");
    PostMachine machine;
    in >> machine;
    EXPECT_TRUE(in.fail());
}

TEST(PostMachineTest, StreamInputRejectsUnknownInstruction) {
    std::istringstream in(
        "POSTMACHINE 1\nHEAD 0\nSTATE 0\nHALTED 0\nTAPE 0\nPROGRAM 1\nMYSTERYOP\n");
    PostMachine machine;
    in >> machine;
    EXPECT_TRUE(in.fail());
}

TEST(PostMachineTest, StreamInputRejectsJumpWithoutTarget) {
    std::istringstream in(
        "POSTMACHINE 1\nHEAD 0\nSTATE 0\nHALTED 0\nTAPE 0\nPROGRAM 1\nJZ\n");
    PostMachine machine;
    in >> machine;
    EXPECT_TRUE(in.fail());
}

TEST(PostMachineTest, StreamInputRejectsJumpTargetOutsideProgram) {
    std::istringstream in(
        "POSTMACHINE 1\nHEAD 0\nSTATE 0\nHALTED 0\nTAPE 0\nPROGRAM 1\nJZ 99\n");
    PostMachine machine;
    in >> machine;
    EXPECT_TRUE(in.fail());
}

TEST(PostMachineTest, StreamInputRejectsStateOutsideProgram) {
    std::istringstream in(
        "POSTMACHINE 1\nHEAD 0\nSTATE 7\nHALTED 0\nTAPE 0\nPROGRAM 1\nHALT\n");
    PostMachine machine;
    in >> machine;
    EXPECT_TRUE(in.fail());
}

// --- Parsing text ---
TEST(PostMachineTest, ParseValidText) {
    PostMachine machine = PostMachine::parse(
        "POSTMACHINE 1\nHEAD 0\nSTATE 0\nHALTED 0\nTAPE 1\n0 1\nPROGRAM 1\nHALT\n");
    EXPECT_EQ(machine.programSize(), 1u);
    EXPECT_TRUE(machine.tapeAt(0));
    EXPECT_FALSE(machine.isHalted());
}

TEST(PostMachineTest, ParseRejectsGarbage) {
    EXPECT_THROW(PostMachine::parse("hello"), std::invalid_argument);
}

TEST(PostMachineTest, ParseRejectsTrailingData) {
    EXPECT_THROW(PostMachine::parse(
        "POSTMACHINE 1\nHEAD 0\nSTATE 0\nHALTED 0\nTAPE 0\nPROGRAM 0\nEXTRA\n"),
        std::invalid_argument);
}

// --- Tape head position guards ---
TEST(PostMachineTest, MoveRightOverflowThrows) {
    PostMachine machine = PostMachine::parse(
        "POSTMACHINE 1\nHEAD 9223372036854775807\nSTATE 0\nHALTED 0\nTAPE 0\nPROGRAM 1\nRIGHT\n");
    EXPECT_THROW(machine.step(), std::overflow_error);
}

TEST(PostMachineTest, MoveLeftUnderflowThrows) {
    PostMachine machine = PostMachine::parse(
        "POSTMACHINE 1\nHEAD -9223372036854775808\nSTATE 0\nHALTED 0\nTAPE 0\nPROGRAM 1\nLEFT\n");
    EXPECT_THROW(machine.step(), std::overflow_error);
}

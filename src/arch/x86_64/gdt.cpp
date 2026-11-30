#include "arch/x86_64/gdt.hpp"

extern "C" void gdtLoadAndFlush(const void* gdtr, uint16_t tssSelector) noexcept;

namespace arch {

  void GlobalDescriptorTable::initialize() noexcept {
    static_assert(sizeof(GlobalDescriptorTable::Descriptor) == 8);
    static_assert(sizeof(GlobalDescriptorTable::SystemDescriptor) == 16);
    static_assert(sizeof(GlobalDescriptorTable::TaskStateSegment) == 104);
    static_assert(sizeof(GlobalDescriptorTable::Table) == 56);
    static_assert(sizeof(GlobalDescriptorTable::Pointer) == 10);

    mTable.nullEntry = Descriptor{};
    mTable.kernelCode = makeSegment(0x9A, 0x02);
    mTable.kernelData = makeSegment(0x92, 0x04);
    mTable.userData = makeSegment(0xF2, 0x04);
    mTable.userCode = makeSegment(0xFA, 0x02);

    mTaskStateSegment = TaskStateSegment{};
    mTaskStateSegment.ist1 = reinterpret_cast<uint64_t>(mDoubleFaultStack) + DOUBLE_FAULT_STACK_SIZE;
    mTaskStateSegment.iopbOffset = sizeof(TaskStateSegment);

    mTable.tss = makeTssDescriptor(reinterpret_cast<uint64_t>(&mTaskStateSegment), sizeof(TaskStateSegment) - 1);

    const Pointer gdtr{
      .limit = sizeof(Table) - 1,
      .base = reinterpret_cast<uint64_t>(&mTable),
    };

    gdtLoadAndFlush(&gdtr, toUInt16(SegmentSelector::Tss));
  }

  void GlobalDescriptorTable::setKernelStack(uint64_t stackTop) noexcept {
    mTaskStateSegment.rsp0 = stackTop;
  }

  constexpr GlobalDescriptorTable::Descriptor GlobalDescriptorTable::makeSegment(uint8_t access,
                                                                                 uint8_t flags) noexcept {
    return Descriptor{
      .limitLow = 0xFFFF,
      .baseLow = 0x0000,
      .baseMiddle = 0x00,
      .access = access,
      .granularity = static_cast<uint8_t>((flags << 4) | 0x0F),
      .baseHigh = 0x00,
    };
  }

  constexpr GlobalDescriptorTable::SystemDescriptor GlobalDescriptorTable::makeTssDescriptor(uint64_t base,
                                                                                             uint32_t limit) noexcept {
    return SystemDescriptor{
      .limitLow = static_cast<uint16_t>(limit & 0xFFFF),
      .baseLow = static_cast<uint16_t>(base & 0xFFFF),
      .baseMiddle = static_cast<uint8_t>((base >> 16) & 0xFF),
      .access = 0x89,
      .granularity = static_cast<uint8_t>((limit >> 16) & 0x0F),
      .baseHigh = static_cast<uint8_t>((base >> 24) & 0xFF),
      .baseUpper = static_cast<uint32_t>((base >> 32) & 0xFFFFFFFF),
      .reserved = 0,
    };
  }

}  // namespace arch

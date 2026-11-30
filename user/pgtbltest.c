#include "kernel/param.h"
#include "kernel/fcntl.h"
#include "kernel/types.h"
#include "kernel/riscv.h"
#include "user/user.h"

#define N (8 * (1 << 20))

void print_pgtbl();
void print_kpgtbl();
void ugetpid_test();  
void pgaccess_test();

int
main(int argc, char *argv[])
{
  print_pgtbl();
  ugetpid_test();
  print_kpgtbl();
  pgaccess_test();
  printf("pgtbltest: all tests succeeded\n");
  exit(0);
}

char *testname = "???";

void
err(char *why)
{
  printf("pgtbltest: %s failed: %s, pid=%d\n", testname, why, getpid());
  exit(1);
}

void
print_pte(uint64 va)
{
    pte_t pte = (pte_t) pgpte((void *) va);
    printf("va 0x%lx pte 0x%lx pa 0x%lx perm 0x%lx\n", va, pte, PTE2PA(pte), PTE_FLAGS(pte));
}

void
print_pgtbl()
{
  printf("print_pgtbl starting\n");
  for (uint64 i = 0; i < 10; i++) {
    print_pte(i * PGSIZE);
  }
  uint64 top = MAXVA/PGSIZE;
  for (uint64 i = top-10; i < top; i++) {
    print_pte(i * PGSIZE);
  }
  printf("print_pgtbl: OK\n");
}

void
ugetpid_test()
{
  int i;

  printf("ugetpid_test starting\n");
  testname = "ugetpid_test";

  for (i = 0; i < 64; i++) {
    int ret = fork();
    if (ret != 0) {
      wait(&ret);
      if (ret != 0)
        exit(1);
      continue;
    }
    if (getpid() != ugetpid())
      err("missmatched PID");
    exit(0);
  }
  printf("ugetpid_test: OK\n");
}

void
print_kpgtbl()
{
  printf("print_kpgtbl starting\n");
  kpgtbl();
  printf("print_kpgtbl: OK\n");
}

void
pgaccess_test()
{
  char *buf;
  unsigned int npages = 32;
  int first_idx = 0, second_idx = 25;
  uint64 abits = 0;

  printf("pgaccess_test starting\n");
  testname = "pgaccess_test";

  buf = sbrk(npages * PGSIZE);
  if (buf == (char*)0xffffffffffffffff)
    err("sbrk failed");

  // gọi lần đầu để "xóa sạch" trạng thái cũ (ví dụ sbrk có thể đã chạm vài trang đầu)
  if (pgaccess((void *)buf, npages, &abits) < 0)
    err("pgaccess failed");

  buf[first_idx * PGSIZE] += 1;   // chạm vào trang 0
  buf[second_idx * PGSIZE] += 1;  // chạm vào trang 25

  // gọi lần hai, kỳ vọng chỉ 2 bit tương ứng được bật
  abits = 0;
  if (pgaccess((void *)buf, npages, &abits) < 0)
    err("pgaccess failed");

  if ((abits & ((1L << first_idx) | (1L << second_idx)))
      != ((1L << first_idx) | (1L << second_idx)))
    err("incorrect access bits set");

  // gọi lần ba ngay sau đó, không truy cập gì thêm
  // kỳ vọng mask = 0 vì bit accessed đã bị xóa ở lần gọi trước
  uint64 abits2 = 0;
  if (pgaccess((void *)buf, npages, &abits2) < 0)
    err("pgaccess failed");

  if (abits2 != 0)
    err("access bits not cleared after previous pgaccess call");

  printf("pgaccess_test: OK\n");
}
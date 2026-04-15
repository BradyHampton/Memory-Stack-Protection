#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/mman.h>
#include<unistd.h>
#include <limits.h>
#include <signal.h>
#include <malloc.h>
#include<string.h>

#define handle_error(msg) do {perror(msg); exit(EXIT_FAILURE);} while(0)

static char *buffer;

/* 
Note: calling printf() from a signal handler is not safe
(and should not be done in production programs), since
printf() is not async-signal-safe; see signal-safety(7).
Nevertheless, we use printf() here as a simple way of
showing that the handler was called. 
*/
static void handler(int sig, siginfo_t *si, void *unused){
  printf("Got SIGSEGV at address: 0x%lx\n", (long) si->si_addr);
  exit(EXIT_FAILURE);
}
  
int main(int argc, char *argv[]){
  char *p, *buffer; // * means 'a pointer to'
	char c; //c is a char
  int pagesize;
	int i = 0, size;
  
  struct sigaction sa;
  sa.sa_flags = SA_SIGINFO;
  sigemptyset(&sa.sa_mask);
  sa.sa_sigaction = handler;
  
  if(sigaction(SIGSEGV, &sa, NULL) == -1)
    handle_error("sigaction");

  // Initializing Pagesize, most systems its 4096 bytes
  pagesize = sysconf(_SC_PAGE_SIZE);
  
  if(pagesize == -1)
    handle_error("sysconf");
 
  //Allocate a buffer; it will have the default protection of PROT_READ|PROT_WRITE. 
  size = pagesize * 10;
  p = memalign(pagesize, size); //Allocating buffer of size of ten pages
  
  if (p == NULL)
    handle_error("memalign");

  memset(p, 0x00, size); // Zeros
  memset(p, 0x41, size); // 'A'
  
  for(i = 0; i < 10; i++){
    /*
    Printing all pages first bytes from first page. 
    The usage of %d format specifier causes compilation warnings.
    */	
	  printf("Address of %d Page: %lx\n", i + 1 , p + (i * pagesize));	
  }

  // TODO: Start writing code here and can define variables for functions above

  const char *first_name = "Brady";      
  const char *last_name  = "Hampton";   
  const char *username   = "bch16";     

  int first_len = strlen(first_name);
  int last_len  = strlen(last_name);
  int user_len  = strlen(username);

  // Helper pointers to specific pages (0-based index)
  char *page5 = p + (4 * pagesize);  // page 5
  char *page6 = p + (5 * pagesize);  // page 6
  char *page7 = p + (6 * pagesize);  // page 7
  char *page8 = p + (7 * pagesize);  // page 8
  char *page9 = p + (8 * pagesize);  // page 9
  char *page10 = p + (9 * pagesize); // page 10

  /* 7. Write first name to first n bytes of pages 9 and 10 and print */
  memcpy(page9, first_name, first_len);
  memcpy(page10, first_name, first_len);

  printf("\n[Q7] Page 9 first %d bytes: ", first_len);
  fwrite(page9, 1, first_len, stdout);
  printf("\n[Q7] Page 10 first %d bytes: ", first_len);
  fwrite(page10, 1, first_len, stdout);
  printf("\n");

  /* 8. mprotect pages 7 and 8 to read/write, write last name, print */
  if (mprotect(page7, 2 * pagesize, PROT_READ | PROT_WRITE) == -1)
    handle_error("mprotect pages 7-8");

  memcpy(page7, last_name, last_len);
  memcpy(page8, last_name, last_len);

  printf("\n[Q8] Page 7 first %d bytes: ", last_len);
  fwrite(page7, 1, last_len, stdout);
  printf("\n[Q8] Page 8 first %d bytes: ", last_len);
  fwrite(page8, 1, last_len, stdout);
  printf("\n");

  /* 9. mprotect pages 5 and 6 to write-only, write username, try to read */
  if (mprotect(page5, 2 * pagesize, PROT_WRITE) == -1)
    handle_error("mprotect pages 5-6");

  memcpy(page5, username, user_len);
  memcpy(page6, username, user_len);

  printf("\n[Q9] Attempting to read from pages 5 and 6...\n");
  // These reads will likely cause SIGSEGV because PROT_READ is not set
  printf("[Q9] Page 5 first byte: %c\n", page5[0]);
  printf("[Q9] Page 6 first byte: %c\n", page6[0]);

  /* 10. Create 2-page buffer and copy pages 7 and 8 into it */
  char *copy_buf = memalign(pagesize, 2 * pagesize);
  if (copy_buf == NULL)
    handle_error("memalign copy_buf");

  memcpy(copy_buf, page7, pagesize);
  memcpy(copy_buf + pagesize, page8, pagesize);

  printf("\n[Q10] Copied pages 7 and 8 into buffer. First %d bytes of buffer: ", last_len);
  fwrite(copy_buf, 1, last_len, stdout);
  printf("\n");

  /* 11. Overwrite buffer with pages 6 and 9 */
  printf("\n[Q11] Overwriting buffer with pages 6 and 9...\n");
  memcpy(copy_buf, page6, pagesize);              
  memcpy(copy_buf + pagesize, page9, pagesize);   // this may not be reached

  printf("Done\n");


  exit(EXIT_SUCCESS);
}
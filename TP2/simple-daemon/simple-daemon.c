#include <unistd.h> /* fork(2), getpid(2), getppid(2) */
#include <stdlib.h> /* EXIT_{SUCCESS, FAILURE} */
#include <stdio.h>  /* fprintf(3) */
#include <signal.h> /* signal(2), SIG{INT,TERM,USR1} */
#include <string.h> /* strerror(3) */
#include <errno.h>  /* errno */

/* Silence warnings */
#define UNUSED(thing) if ( thing ) {;}

/* Daemon states */
typedef enum { 
  not_running, incr_counter, print_counter, dead
} daemon_state;

/* Global state */
daemon_state    state = not_running;

int   counter = 0; 

void sigint_handler( int signum ) { 
  state = incr_counter;   
  signal( SIGINT, sigint_handler );  
  UNUSED( signum );
}

void sigusr1_handler( int signum ) { 
  state = print_counter;   
  signal( SIGUSR1, sigusr1_handler );  
  UNUSED( signum );
}

void sigterm_handler( int signum ) { 
  state = dead; 
  UNUSED( signum );
}

/* Main daemon code */
int finite_state_machine( int argc, char *argv[] ) { 
  int      narg;
  
  for ( narg = 1 ; narg < argc ; narg++ ) {
    printf( "\targ[%d]: '%s'\n", narg, argv[ narg ] );
  }
  
  /* Init signal handlers */
  signal( SIGINT , sigint_handler  );
  signal( SIGUSR1, sigusr1_handler );
  signal( SIGTERM, sigterm_handler );

  while ( 1 ) { 
    switch ( state ) { 
    case not_running :
      break;
    case incr_counter :
      counter++;
      state = not_running;
      break; 
    case print_counter :
      printf( "Counter in %d: %d\n", getpid(), counter );
      state = not_running;
      break;
    case dead :
      printf( "Process of PID %d *actually* killed!\n", getpid() );
      exit( EXIT_SUCCESS );
    } /* !switch state */

    /* Wait for next signal */
    pause(); 
  }
  /* Never reached */
  return EXIT_SUCCESS;
}

/* Simple fork(2) */
int daemonize( int (*do_work)(int,char*[]), int argc, char *argv[] ) {
  pid_t pid = fork();
  switch ( pid ) { 
  case -1 : /* Handle error */
    fprintf( stderr, "Unable to fork: %s\n", strerror( errno ) );
    return EXIT_FAILURE;
  case 0 : /* Executed in the new process (son) */
    printf( "G'day. I am daemon of PID %d, my father has PID %d.\n", getpid(), getppid() );
    return do_work( argc, argv );
  default : /* Executed in the current process (father) */
    printf( "Process of PID %d launched daemon with PID %d.\n", getpid(), pid );
    return EXIT_SUCCESS;
  }
}

int main ( int argc, char *argv[] ) {
  /* Launch son */
  daemonize( finite_state_machine, argc, argv );
  /* Executed only by the father */
  exit( finite_state_machine( argc, argv ) );
}

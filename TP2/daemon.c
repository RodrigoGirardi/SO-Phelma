/**
 * @file daemon.c
 * @author François Cayre <francois.cayre@grenoble-inp.fr>
 * @date Thu Dec 28 12:35:34 2017
 * @brief Daemon entry point.
 *
 * Daemon entry point.
 */

#include "config.h"
#include "logging.h"
#include "list.h"
#include "event.h"

#include <unistd.h>
#include <ctype.h>
#include <signal.h>
#include <time.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>

/* Globals, because ANSI C signal handlers have no parameters. */

gvars globals = { nil, NULL, not_running };

static list          globals_events( gvars glob ) {
  return glob.events;
}

static void          globals_set_events( gvars *glob, list events ) {
  glob->events = events;
}

FILE         *globals_logfile( gvars glob ) {
  return glob.logfile;
}

static void          globals_set_logfile( gvars *glob, FILE *logfile ) {
  glob->logfile = logfile;
}

static daemon_state  globals_daemon_state( gvars glob ) {
  return glob.state;
}

static void          globals_set_daemon_state( gvars *glob, daemon_state state ) {
  glob->state = state;
}

/*
   Lock file management.
*/


/* Returns 0 in case lock file does not exist or PID can't be read. */
static int lock_file_exists( void ) {
  FILE *fp = fopen( LOCK_DAEMON, "rt" );

  if ( !fp ) {
    return 0;
  }
  else {
    int pid = -1;

    if ( 1 != fscanf( fp, "%d", &pid ) ) {
      ABORT( globals_logfile( globals ), "Can't read daemon PID.\n" );
    }
    fclose( fp );

    return pid;
  }
}

/* Create lock file, store PID inside. */
static int create_lock_file( void ) {
  FILE *fp = fopen( LOCK_DAEMON, "w" );

  if ( !fp ) {
    ABORT( globals_logfile( globals ), LOCK_DAEMON );
  }

  fprintf( fp, "%d\n", getpid() );

  fclose( fp );

  return 0;
}


/*
   Upon call to exit...
*/

void delete_lock_file( void ) {
  LOG( globals_logfile( globals ), "* Deleting lock file.\n" );

  if ( -1 == unlink( LOCK_DAEMON ) ) {
    ABORT( globals_logfile( globals ), "Can't delete lock file" );
  }
  return;
}

static void delete_event_list( void ) {
  list events = globals_events( globals );

  LOG( globals_logfile( globals ), "* Deleting event list.\n" );
  delete( events, del_event );
}

static void  close_log_file( void ) {
  LOG( globals_logfile( globals ), "* Closing log file.\n" );
  fclose( globals_logfile( globals ) );
}


/* Find next alarm. */
static void set_next_alarm( void ) {
  list events = globals_events( globals );

  if ( empty( events ) ) {
    LOG( globals_logfile( globals ), "No next event.\n" );
  }
  else {
    event   ev = car( events );
    int   when = event_date( ev ) - time( NULL );

    LOG( globals_logfile( globals ), "Next event in %d sec.\n", when );
    alarm( when );
  }
}


/*
   Signal handlers.
 */


static void sigalrm_handler( int signum ) {

  /* TODO: Reload signal handler? */

  globals_set_daemon_state( &globals, exec_command );

  return;
  UNUSED( signum );
}

static void sigint_handler( int signum ) {

  /* TODO: Reload signal handler? */

  globals_set_daemon_state( &globals, load_commands );

  return;
  UNUSED( signum );
}

static void sigusr1_handler( int signum ) {

  /* TODO: Reload signal handler? */

  globals_set_daemon_state( &globals, print_info );

  return;
  UNUSED( signum );
}

static void sigterm_handler( int signum ) {

  /* TODO: Reload signal handler? */

  globals_set_daemon_state( &globals, exiting );

  return;
  UNUSED( signum );
}

/*
  Daemon entry point.
 */
static void main_daemon( int argc, char *argv[] ) {

  /* TODO: Register functions to be called on exit(3) !in reverse order! */


  /* TODO: Register signal handlers. */


  /* Create log and lock files. */
  globals_set_logfile( &globals, open_log_file( LOG_DAEMON ) );

  create_lock_file();

  /* Start logging. */
  LOG( globals_logfile( globals ), "Up and running.\n" );

  /* TODO: Force loading of config file. */


  /* Finite state machine. */
  while( 1 ) {

    switch( globals_daemon_state( globals ) ) {

    case not_running :
      break;

    case exec_command :

      if ( !empty( globals_events( globals ) ) ) {
        list   events = globals_events( globals );
        event      ev;
        char     buff[1+STRLEN];

        ev = pop( events );
        globals_set_events( &globals, events );
        snprintf( buff, STRLEN, "Executing: %s.\n", event_command( ev ) );
        LOG( globals_logfile( globals ), buff );
        set_next_alarm();
        system( event_command( ev ) );
      }
      break;

    case load_commands :

      delete( globals_events( globals ), del_event );

      globals_set_events( &globals, read_events( CONF_DAEMON ) );

      LOG( globals_logfile( globals ), "Events loaded.\n" );

      set_next_alarm();

      break;

    case print_info :
      do {
        list events = globals_events( globals );
        int       n = length( events );

        printf( "\nRunning with PID %d.\n", getpid() );

        if ( 0 == n ) {
          printf( "* No next event (reload updated config file).\n" );
        }
        else {
          printf( "* %d event%s remaining:\n\n", n, n > 1 ? "s" : "" );
          visit( events, print_event );
        }
      } while ( 0 );
      break;

    case exiting :

      LOG( globals_logfile( globals ), "Exiting.\n" );

      exit( EXIT_SUCCESS );

      break;
    }

    globals_set_daemon_state( &globals, not_running );

    /* TODO: Wait for signals */

  }

  return;
  UNUSED( argc );
  UNUSED( argv );
}

/* Create daemon. */
static int daemonize( void (*exec_daemon)(int,char*[]), int argc, char *argv[] ) {

  /* TODO: Use double fork and setsid to launch daemon entry point. */


  return EXIT_SUCCESS;
}


/* Cosmetics. */
static void print_usage( FILE *fp, char *progname ) {

  fprintf( fp, "\n%s  - A toy cron daemon.\n\n", progname );
  fprintf( fp, "  Usage: %s [--]command\n\n", progname );
  fprintf( fp, "  Available commands:\n\n" );
  fprintf( fp, "    help\tPrint this help.\n" );
  fprintf( fp, "    start\tStart %s daemon.\n", progname );
  fprintf( fp, "    stop\tStop %s daemon.\n", progname );
  fprintf( fp, "    restart\tRestart %s daemon.\n", progname );
  fprintf( fp, "    reload\tReload %s config file.\n", progname );
  fprintf( fp, "    status\tPrint %s daemon status.\n", progname );
  fprintf( fp, "\n" );
}


/* Main entry point, check args */
int main ( int argc, char *argv[] ) {

  int        pid = -1;
  char *progname = argv[0];

  /* Remove garbage at start of argv[0] */
  while( !isalpha( *(progname++) ) );
  progname--;

  if ( 2 != argc ) {
    print_usage( stderr, progname );
    exit( EXIT_FAILURE );
  }

  pid = lock_file_exists();

  /* TODO: Handle 'restart' command.
     Hint: Report failure on exiting if daemon is not running,
     otherwise terminate it and launch new one.
   */
  if ( strstr( argv[1], "restart" ) ) {
    if ( -1 == pid ) {
      fprintf( stderr, "No %s daemon running.\n", progname );
      exit( EXIT_FAILURE );
    }
    else {
    }

    exit( EXIT_SUCCESS );
  }

  /* TODO: Handle 'start' command.
     Hint: If daemon is already running, report failure on exiting.
     Otherwise, launch daemon entry point.
   */
  if ( strstr( argv[1], "start" ) ) {
    if ( pid ) {
      fprintf( stderr, "%s running, not launching daemon.\n", progname );
      exit( EXIT_FAILURE );
    }


    exit( EXIT_SUCCESS );
  }

  /* TODO: Handle 'stop' command.
     Hint: If daemon is not running, report failure on exiting.
     Otherwise, terminate it.
   */
  if ( strstr( argv[1], "stop" ) ) {
    if ( -1 == pid ) {
      fprintf( stderr, "No %s daemon running.\n", progname );
      exit( EXIT_FAILURE );
    }
    else {
    }

    exit( EXIT_SUCCESS );
  }

  /* TODO: Handle 'status' command.
     Hint: If daemon is not running, report failure on exiting.
     Otherwise, send SIGUSR1 signal.
   */
  if ( strstr( argv[1], "status" ) ) {
    if ( -1 == pid ) {
      fprintf( stderr, "No %s daemon running.\n", progname );
      exit( EXIT_FAILURE );
    }
    else {
    }

    exit( EXIT_SUCCESS );
  }

  /* TODO: Handle 'status' command.
     Hint: If daemon is not running, report failure on exiting.
     Otherwise, reload config file.
   */
  if ( strstr( argv[1], "reload" ) ) {
    if ( -1 == pid ) {
      fprintf( stderr, "No %s daemon running.\n", progname );
      exit( EXIT_FAILURE );
    }
    else {
    }

    exit( EXIT_SUCCESS );
  }

  if ( strstr( argv[1], "help" ) ) {
    print_usage( stdout, progname );
    exit( EXIT_SUCCESS );
  }

  /* No known command, report failure on exiting. */
  print_usage( stderr, progname );
  exit( EXIT_FAILURE );
}

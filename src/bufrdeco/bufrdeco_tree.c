/***************************************************************************
 *   Copyright (C) 2013-2026 by Guillermo Ballester Valor                  *
 *   gbv@ogimet.com                                                        *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the                         *
 *   Free Software Foundation, Inc.,                                       *
 *   59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.             *
 ***************************************************************************/
/*!
 \file bufrdeco_tree.c
 \brief This file has the code which parse sequences in a bufr
*/
#include "bufrdeco_internal.h"

/*!
  \fn int get_unexpanded_descriptor_array_from_sec3 ( struct bufr_sequence *s, struct bufrdeco *b )
  \brief Set to a struct \ref bufr_sequence an unexpanded descriptor array from sec3 in a BUFR report
  \param [out] s Pointer to the target struct \ref bufr_sequence
  \param [in] b Pointer to the base struct \ref bufrdeco
  \return If succeeded return 0, 1 if Section 3 has more than NMAXSEQ_DESCRIPTORS descriptors

  Here we get a struct \ref bufr_sequence from the data about descriptors stored in sec3 of a bufr report
*/
int get_unexpanded_descriptor_array_from_sec3 ( struct bufr_sequence *s, struct bufrdeco *b )
{
  buf_t i;

  bufrdeco_assert (b != NULL && s != NULL);
  
  // Section 3 can have more descriptors than a sequence of the tree
  if ( b->sec3.ndesc > NMAXSEQ_DESCRIPTORS )
    {
      snprintf ( b->error, sizeof ( b->error ), "%s(): %u descriptors in Section 3, the limit is %u\n", __func__,
                 b->sec3.ndesc, ( buf_t ) NMAXSEQ_DESCRIPTORS );
      return 1;
    }

  // First we copy the array descriptors in sec3 as level0
  for ( i = 0; i < b->sec3.ndesc ; i++ )
    {
      memcpy ( & ( s->lseq[i] ), & ( b->sec3.unexpanded[i] ), sizeof ( struct bufr_descriptor ) );
    }
  s->ndesc = b->sec3.ndesc;
  return 0;
}


/*!
  \fn int bufrdeco_parse_tree_recursive ( struct bufrdeco *b, struct bufr_sequence *father, buf_t father_idesc, const char *key )
  \brief Parse the descriptor tree in a recursive way
  \param [in] key String with descriptor in form 'FXXYYY'
  \param [in,out] father Pointer to the father struct \ref bufr_sequence
  \param [in] father_idesc Index of sequence descriptor in father \ref bufr_sequence which this sequence derived  
  \param [in,out] b Pointer to the base struct \ref bufrdeco
  \return 0 if success, 1 otherwise
 */
int bufrdeco_parse_tree_recursive ( struct bufrdeco *b, struct bufr_sequence *father,  buf_t father_idesc, const char *key )
{
  buf_t i, j;
  struct bufr_sequence *l;
  

  bufrdeco_assert (b != NULL);
  
  if ( key == NULL )
    {
      // case first layer
      memset ( b->tree, 0, sizeof ( struct bufrdeco_expanded_tree ) ); //reset memory
      b->tree->nseq = 1; // Set current number of sequences in tree, i.e. 1
      l = & ( b->tree->seq[0] ); // This is to write easily
      memcpy ( l->key, "000000", sizeof ( "000000" ) ); // Key '000000' is the first descriptor of first sequence of level 0
      l->level = 0; // Level 0
      l->father = NULL; // This layer is God, it has not father
      l->father_idesc = father_idesc; // No meaning here
      l->iseq = 0; // first
      memcpy ( l->name, "Main sequence from SEC3", sizeof ( "Main sequence from SEC3" ) ); // Name of sequence
      // here we get l->ndesc and l->lsec[] array
      if ( get_unexpanded_descriptor_array_from_sec3 ( l, b ) )
        {
          return 1;
        }
    }
  else
    {
      // First increase nseq counter. The caller has checked that there is room
      ( b->tree->nseq ) ++;
      buf_t nl = b->tree->nseq; // To write code easily
      l = & ( b->tree->seq[nl - 1] ); // To write code easily
      strcpy ( l->key, key ); // Set the key of sequence in table d (f == 3)
      l->level = father->level + 1; // level for sequence
      l->father = father; // set the father
      l->father_idesc = father_idesc; // Set the father idesc
      l->iseq = nl - 1; // index of sequence in tree

      // here we get ndesc and lsec array from table d
      if ( bufrdeco_tableD_get_descriptors_array ( l, b, key ) )
        {
          return 1; // something went wrong
        }
    }

  // Set init replication level values from father, copying the one in replicated[0]
  for ( i = 1 ; i < l->ndesc ; i++)
  {
    l->replicated[i] = l->replicated[0];
  }
    
  // Checks for replication levels, no data present, event or conditioning event
  for ( i = 0; i < l->ndesc ; i++ )
    {
      struct bufr_descriptor *d = & ( l->lseq[i] ); // To write/read code easily

      if (d->f == 0)
      { 
        buf_t iaux;
        if (bufr_find_tableB_index ( &iaux, &b->tables->b, d->c))
        {
          snprintf ( b->error, sizeof (b->error ), "%s(): descriptor '%s' not found in table B\n", __func__, d->c );
          return 1; // descritor not found
        }
      }

      // Case of replication
      if ( d->f == 1 )
        {
          buf_t first = ( d->y == 0 ) ? i + 2 : i + 1; // a delayed replicator follows if y == 0
          if ( first + d->x > l->ndesc )
            {
              snprintf ( b->error, sizeof ( b->error ), "%s(): replicator '%s' goes past the end of its sequence\n", __func__, d->c );
              return 1;
            }
          if ( d->y == 0 && ( l->lseq[i + 1].f != 0 || l->lseq[i + 1].x != 31 ) )
            {
              snprintf ( b->error, sizeof ( b->error ), "%s(): '%s' after the replicator '%s' is not a replication factor\n", __func__,
                         l->lseq[i + 1].c, d->c );
              return 1;
            }
          for ( j = first; j < first + d->x; j++ )
            {
              l->replicated[j]++;
            }
        }


      if ( d->f == 2 )
        {
          // check for no data present descriptors
          if ( d->x == 21 &&
               d->y > 0 )
            {
              if ( ( d->y + i ) < l->ndesc )
                {
                  l->no_data_present.active = 1;
                  l->no_data_present.first = i + 1;
                  l->no_data_present.last = i + d->y;

                }
              else
                {
                  // range of no data present out of sequence
                  snprintf ( b->error, sizeof (b->error),"%s(): Range of 'no data present' out of sequence limits\n" , __func__);
                  return 1;
                }
            }

          // Check for event descriptors
          if ( d->x == 41 )
            {
              if ( d->y == 0 && ( i + 1 ) < l->ndesc )
                {
                  l->event.active = 1;
                  l->event.first = i + 1;
                  l->event.last = l->ndesc - 1; // at the moment mark upto final sequence
                }
              else if ( ( d->y == 255 ) &&  l->event.active )
                {
                  l->event.last = i;
                }
              else
                {
                  snprintf ( b->error, sizeof (b->error),"%s(): unexpected or wrong event descriptor\n" , __func__);
                  return 1;
                }
            }

          // Check for conditioning event descriptors
          if ( d->x == 42 )
            {
              if ( d->y == 0 && ( i + 1 ) < l->ndesc )
                {
                  l->cond_event.active = 1;
                  l->cond_event.first = i + 1;
                  l->cond_event.last = l->ndesc - 1; // at the moment mark upto final sequence
                }
              else if ( ( d->y == 255 ) &&  l->cond_event.active )
                {
                  l->cond_event.last = i;
                }
              else
                {
                  snprintf ( b->error, sizeof (b->error),"%s(): unexpected or wrong conditioning event event descriptor\n" , __func__);
                  return 1;
                }
            }

          // Check for categorical forecasts descriptors
          if ( d->x == 43 )
            {
              if ( d->y == 0 && ( i + 1 ) < l->ndesc )
                {
                  l->cat_forecast.active = 1;
                  l->cat_forecast.first = i + 1;
                  l->cat_forecast.last = l->ndesc - 1; // at the moment mark upto final sequence
                }
              else if ( ( d->y == 255 ) &&  l->cat_forecast.active )
                {
                  l->cat_forecast.last = i;
                }
              else
                {
                  snprintf ( b->error, sizeof (b->error),"%s(): unexpected or wrong categorical forecasts descriptor\n" , __func__);
                  return 1;
                }
            }
        }
    }

  // now we detect sons and go to parse them
  for ( i = 0; i < l->ndesc ; i++ )
    {
      // we search for descriptors with f == 3
      if ( l->lseq[i].f != 3 )
        {
          l->sons[i] = NULL;
          continue;
        }
      if ( b->tree->nseq >= BUFR_MAX_EXPANDED_SEQUENCES )
        {
          snprintf ( b->error, sizeof ( b->error ), "%s(): The tree of descriptors needs more than %u sequences\n", __func__,
                     BUFR_MAX_EXPANDED_SEQUENCES );
          return 1;
        }
      l->sons[i] = & ( b->tree->seq[b->tree->nseq] );
      l->sons[i]->replicated[0] = l->replicated[i]; // This is a trick to pass replication level to sons
      
      // we then recursively parse the son
      if ( bufrdeco_parse_tree_recursive ( b, l, i, l->lseq[i].c ) )
        {
          return 1;
        }
    }

  // if we are here all gone well
  return 0;
}


